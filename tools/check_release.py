#!/usr/bin/env python3
"""check_release.py — does a GitHub release carry every app on every platform?

    python tools/check_release.py v0.7.0            # exit 1, naming what is missing
    python tools/check_release.py v0.7.0 --plan     # only print what a release must carry

Why it exists (2026-12-18): 0.5.5 and 0.6.0 were published with the Linux and
macOS archives only. The release order lived in the OKF log as prose, its last
steps (the Windows installer, the APKs, `mago feed`) were done by hand on one
computer, and nothing failed when they were skipped. So every installed copy's
update check answered 404 for two releases, and no phone could download 0.6.0.
See okf/discussion/2026-12-18-the-release-that-lost-its-assets.md.

What a release must carry is the author's (2026-12-18): Windows (.exe), Linux
(AppImage) and Android (.apk) for every app; Hormiga Server ships inside
voidhormiga-cli on Windows and Linux; macOS is optional.

It reads the release through `gh` (the GitHub CLI) and the feed through one
HTTPS GET of the repository's own `releases/latest/download/void-updates.json`
when the tag is the latest release. It writes nothing.
"""
from __future__ import annotations

import json
import subprocess
import sys
import urllib.request

REPO = "migriv24/VoidHormiga"

# (file name stem, what it is) — the apps, as their installers and APKs are named
APPS = [
    ("VoidHormiga", "Void Hormiga"),
    ("HormigaCalendar", "Hormiga Calendar"),
    ("HormigaMaps", "Hormiga Maps"),
    ("HormigaNotes", "Hormiga Notes"),
    ("HormigaPlaza", "Hormiga Plaza"),
    ("HormigaPagina", "Hormiga Pagina"),
]


def required(version: str) -> list[tuple[str, str]]:
    """(asset name, why) for every asset the release must carry."""
    v = version
    need = [
        # Windows: one installer holds every app (Start-menu shortcuts start each by name)
        (f"VoidHormiga-{v}-windows-x64-setup.exe", "Windows installer (every app, and the server's CLI)"),
        ("VoidHormiga-windows-x64-setup.exe", "Windows installer, the version-free name a download page links"),
        # Linux: the archive (every binary, the server's CLI) and one AppImage per app
        (f"VoidHormiga-{v}-linux-x64.tar.gz", "Linux archive (every app, and the server's CLI)"),
        ("VoidHormiga-linux-x64.tar.gz", "Linux archive, version-free"),
        ("SHA256SUMS-linux-x64.txt", "Linux archive checksums"),
        ("SHA256SUMS-appimage.txt", "AppImage checksums"),
        # the update feed every installed copy reads (void.json's identity.feed)
        ("void-updates.json", "the update feed: without it every update check answers 404"),
        ("SHA256SUMS.txt", "checksums of the Windows installer and the APKs"),
    ]
    for stem, what in APPS:
        need.append((f"{stem}-{v}-x86_64.AppImage", f"{what} for Linux (AppImage)"))
        need.append((f"{stem}-x86_64.AppImage", f"{what} AppImage, version-free"))
        need.append((f"{stem}-{v}.apk", f"{what} for Android"))
        need.append((f"{stem}-android-arm64.apk", f"{what} APK, version-free"))
    return need


def main(argv: list[str]) -> int:
    if len(argv) < 2 or not argv[1].startswith("v"):
        print(__doc__)
        return 2
    tag = argv[1]
    version = tag[1:]
    need = required(version)
    if "--plan" in argv:
        for name, why in need:
            print(f"{name:52} {why}")
        return 0
    try:
        out = subprocess.run(["gh", "release", "view", tag, "--repo", REPO, "--json", "assets,isDraft"],
                             capture_output=True, text=True, check=True).stdout
        # the latest release is the one `gh release view` names when given no tag
        latest_tag = json.loads(subprocess.run(["gh", "release", "view", "--repo", REPO, "--json", "tagName"],
                                               capture_output=True, text=True, check=True).stdout)["tagName"]
    except (OSError, subprocess.CalledProcessError) as e:
        print(f"check_release: cannot read release {tag}: {getattr(e, 'stderr', '') or e}", file=sys.stderr)
        return 2
    rel = json.loads(out)
    have = {a["name"] for a in rel.get("assets", [])}
    missing = [(n, why) for n, why in need if n not in have]
    for n, why in missing:
        print(f"MISSING  {n:52} {why}")
    problems = len(missing)

    # the feed, as an installed copy reads it, when this is the release it reads
    is_latest = latest_tag == tag and not rel.get("isDraft")
    if is_latest:
        url = f"https://github.com/{REPO}/releases/latest/download/void-updates.json"
        try:
            with urllib.request.urlopen(url, timeout=20) as r:
                feed = json.loads(r.read().decode("utf-8"))
            latest = feed.get("applications", {}).get("voidhormiga", {}).get("latest")
            if str(latest) != version:
                print(f"FEED     says latest {latest!r}, not {version!r}: installed copies will not be offered it")
                problems += 1
        except Exception as e:  # a 404 is the very failure this exists for
            print(f"FEED     {url} cannot be read: {e}")
            problems += 1
    if problems:
        print(f"{tag}: {problems} problem(s); {len(need) - len(missing)} of {len(need)} assets present")
        return 1
    print(f"{tag}: every app on every platform, {len(need)} assets" + (", and the feed says it" if is_latest else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
