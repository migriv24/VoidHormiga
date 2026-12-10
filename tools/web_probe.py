"""web_probe.py - drive a rendered Hormiga page in headless Chrome and ask it questions.

A screenshot shows what a page looks like; it cannot show what a button DOES.
The directory carousel's arrows were declared fixed on 2026-11-18 from reading
the script, and the author found them still dead on 2026-12-05 (see
okf/discussion/2026-12-05-the-arrows-we-fixed-by-reading.md). This tool clicks.

    python tools/web_probe.py <page.html> <script.js> [--width 1280] [--height 900]
    python tools/web_probe.py <page.html> "" --shots out/home [--max 12]

`--shots PREFIX` scrolls the page one screen at a time, the way a visitor does,
and writes PREFIX-00.png, PREFIX-01.png ... one per screen, after the entrances
of that screen have played. A full-page capture would stretch the viewport to
the page's height, and every `vh` on the page with it (a layered band of
`86vh` would be thousands of pixels tall), so it is never used.

The script is evaluated in the page after load (and after a short settle for
the page's own scripts); it may return a Promise. Whatever it returns is printed
as JSON. Standard library plus `websockets` only; Chrome or Edge must be
installed. Never loads anything but the file it is given.
"""
from __future__ import annotations

import asyncio
import json
import os
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import urllib.request
from pathlib import Path

CANDIDATES = [
    r"C:\Program Files\Google\Chrome\Application\chrome.exe",
    r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe",
    "/usr/bin/google-chrome", "/usr/bin/chromium", "/usr/bin/chromium-browser",
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
]


def find_browser() -> str:
    env = os.environ.get("HORMIGA_CHROME")
    if env and Path(env).exists():
        return env
    for c in CANDIDATES:
        if Path(c).exists():
            return c
    for n in ("google-chrome", "chromium", "chrome", "msedge"):
        p = shutil.which(n)
        if p:
            return p
    sys.exit("web_probe: no Chrome/Edge found (set HORMIGA_CHROME)")


def free_port() -> int:
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


async def run(page: Path, script: str, width: int, height: int, settle: float,
              shots: str = "", max_shots: int = 12) -> object:
    import websockets  # noqa: PLC0415 - optional dependency, only needed here

    port = free_port()
    prof = tempfile.mkdtemp(prefix="hormiga-probe-")
    proc = subprocess.Popen(
        [find_browser(), "--headless=new", f"--remote-debugging-port={port}",
         f"--user-data-dir={prof}", f"--window-size={width},{height}",
         "--no-first-run", "--no-default-browser-check", "--hide-scrollbars",
         "--force-color-profile=srgb",  # a screenshot means the same colours on every machine
         "--allow-file-access-from-files", "about:blank"],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        ws_url = None
        for _ in range(100):
            try:
                with urllib.request.urlopen(f"http://127.0.0.1:{port}/json") as r:
                    tabs = json.load(r)
                ws_url = next(t["webSocketDebuggerUrl"] for t in tabs if t.get("type") == "page")
                break
            except Exception:  # noqa: BLE001 - the browser is still starting
                time.sleep(0.1)
        if not ws_url:
            sys.exit("web_probe: the browser never opened its debugging port")
        async with websockets.connect(ws_url, max_size=None) as ws:
            seq = 0

            async def call(method, **params):
                nonlocal seq
                seq += 1
                me = seq
                await ws.send(json.dumps({"id": me, "method": method, "params": params}))
                while True:
                    msg = json.loads(await ws.recv())
                    if msg.get("id") == me:
                        if "error" in msg:
                            raise RuntimeError(msg["error"])
                        return msg.get("result", {})

            await call("Page.enable")
            await call("Runtime.enable")
            await call("Page.navigate", url=page.resolve().as_uri())
            # wait for load, then let the page's own scripts settle
            deadline = time.time() + 15
            while time.time() < deadline:
                r = await call("Runtime.evaluate", expression="document.readyState",
                               returnByValue=True)
                if r.get("result", {}).get("value") == "complete":
                    break
                await asyncio.sleep(0.1)
            await asyncio.sleep(settle)
            if shots:
                import base64  # noqa: PLC0415
                Path(shots).parent.mkdir(parents=True, exist_ok=True)
                total = (await call("Runtime.evaluate", returnByValue=True,
                                    expression="document.documentElement.scrollHeight"))["result"]["value"]
                written = []
                for k in range(max_shots):
                    y = k * height
                    if y >= total:
                        break
                    await call("Runtime.evaluate", expression=f"window.scrollTo(0,{y})")
                    await asyncio.sleep(1.4)  # the screen's entrances play
                    png = (await call("Page.captureScreenshot", format="png"))["data"]
                    out = f"{shots}-{k:02d}.png"
                    Path(out).write_bytes(base64.b64decode(png))
                    written.append(out)
                if not script.strip():
                    return {"page_height": total, "shots": written}
            r = await call("Runtime.evaluate", expression=f"(async()=>{{{script}}})()",
                           awaitPromise=True, returnByValue=True)
            if "exceptionDetails" in r:
                return {"exception": r["exceptionDetails"].get("exception", {}).get(
                    "description", str(r["exceptionDetails"]))}
            return r.get("result", {}).get("value")
    finally:
        proc.terminate()
        try:
            proc.wait(5)
        except Exception:  # noqa: BLE001
            proc.kill()
        shutil.rmtree(prof, ignore_errors=True)


def main() -> None:
    args = sys.argv[1:]
    if len(args) < 2:
        sys.exit(__doc__)
    page, script = Path(args[0]), args[1]
    if script and Path(script).is_file():
        script = Path(script).read_text(encoding="utf-8")
    width = int(args[args.index("--width") + 1]) if "--width" in args else 1280
    height = int(args[args.index("--height") + 1]) if "--height" in args else 900
    settle = float(args[args.index("--settle") + 1]) if "--settle" in args else 0.6
    shots = args[args.index("--shots") + 1] if "--shots" in args else ""
    max_shots = int(args[args.index("--max") + 1]) if "--max" in args else 12
    out = asyncio.run(run(page, script, width, height, settle, shots, max_shots))
    print(json.dumps(out, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
