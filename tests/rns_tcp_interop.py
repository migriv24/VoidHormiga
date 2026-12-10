"""Reticulum over TCP: our interface (src/sync/rns_tcp) against the reference and itself.

    python rns_tcp_interop.py <hormiga_rns_tcp_peer>

Every node is its own process on 127.0.0.1 (Palabra's node is one per process).
The topologies are the ones a station meets (plans/reticulum-everywhere-2026-12-07.md):

  cpp-client-to-py-server   our client dials the reference's TCPServerInterface
  py-client-to-cpp-server   the reference's TCPClientInterface dials our server
  through-py-entry          two of our nodes both dial OUT to a reference transport
                            node and link through it (a public entry point)
  through-cpp-entry         the same through OUR transport node (a station with an
                            open port, being an entry point)
  big-through-cpp-entry     a 60 KB message (a Resource) the same way
  dial-before-entry         a client started before its entry point exists: it
                            keeps dialing, with backoff, and links once it is up

The reference's tests need `pip install rns` in the Python that runs this; without
it they are skipped and said so. The others need nothing but this build.
"""
import os
import socket
import subprocess
import sys
import tempfile
import time

APP, ASPECTS = "voidpalabra", "sync"
MSG = b"hormiga over tcp"


def free_port():
    s = socket.socket()
    s.bind(("127.0.0.1", 0))
    p = s.getsockname()[1]
    s.close()
    return p


def rns_config(d, interface, transport):
    os.makedirs(d, exist_ok=True)
    with open(os.path.join(d, "config"), "w") as f:
        f.write(f"""[reticulum]
  enable_transport = {"Yes" if transport else "No"}
  share_instance = No
  panic_on_interface_error = Yes

[logging]
  loglevel = 1

[interfaces]
{interface}
""")


def server_iface(port):
    return f"""  [[TCP]]
    type = TCPServerInterface
    enabled = yes
    listen_ip = 127.0.0.1
    listen_port = {port}"""


def client_iface(port):
    return f"""  [[TCP]]
    type = TCPClientInterface
    enabled = yes
    target_host = 127.0.0.1
    target_port = {port}"""


# ── the reference's side, run as a child of this script ──────────────────────

def py_role(role, d, port, seconds):
    import RNS
    say = lambda s: print(s, flush=True)
    if role == "entry":
        rns_config(d, server_iface(port), True)
        RNS.Reticulum(configdir=d, loglevel=RNS.LOG_ERROR)
        say("ENTRY up")
        time.sleep(seconds)
        return 0
    if role == "echo-server":
        rns_config(d, server_iface(port), False)
        RNS.Reticulum(configdir=d, loglevel=RNS.LOG_ERROR)
        dest = RNS.Destination(RNS.Identity(), RNS.Destination.IN, RNS.Destination.SINGLE, APP, ASPECTS)

        def established(link):
            say("LINK")
            link.set_packet_callback(lambda data, p: (RNS.Packet(link, data).send(), say("ECHOED")))
        dest.set_link_established_callback(established)
        end = time.time() + seconds
        while time.time() < end:
            dest.announce(app_data=b"python-echo")
            time.sleep(1)
        return 0
    if role == "client":
        rns_config(d, client_iface(port), False)
        RNS.Reticulum(configdir=d, loglevel=RNS.LOG_ERROR)
        heard, got = {}, {}

        class Handler:
            aspect_filter = APP + "." + ASPECTS

            def received_announce(self, destination_hash, announced_identity, app_data):
                if app_data and b"echo" in app_data:
                    heard.setdefault("d", announced_identity)
        RNS.Transport.register_announce_handler(Handler())
        end = time.time() + seconds
        while "d" not in heard and time.time() < end:
            time.sleep(0.1)
        if "d" not in heard:
            say("RESULT fail no announce heard")
            return 1
        out = RNS.Destination(heard["d"], RNS.Destination.OUT, RNS.Destination.SINGLE, APP, ASPECTS)
        link = RNS.Link(out)
        link.set_packet_callback(lambda data, p: got.setdefault("data", data))
        link.set_link_established_callback(lambda l: RNS.Packet(l, MSG).send())
        while "data" not in got and time.time() < end:
            time.sleep(0.1)
        if got.get("data") == MSG:
            say("RESULT ok")
            return 0
        say("RESULT fail no echo")
        return 1
    return 2


# ── the driver ───────────────────────────────────────────────────────────────

class Proc:
    def __init__(self, name, argv):
        self.name = name
        self.p = subprocess.Popen(argv, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)

    def wait(self, timeout):
        try:
            self.out, _ = self.p.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            self.p.kill()
            self.out, _ = self.p.communicate()
        return self.out

    def kill(self):
        if self.p.poll() is None:
            self.p.kill()
        try:
            self.out, _ = self.p.communicate(timeout=5)
        except Exception:
            self.out = ""


def main():
    peer = os.path.abspath(sys.argv[1])
    tmp = tempfile.mkdtemp(prefix="hormiga_rns_tcp")
    me = os.path.abspath(__file__)
    try:
        import RNS  # noqa: F401
        have_rns = True
    except ImportError:
        have_rns = False

    def cpp(role, name, *args, seconds=40):
        return Proc("c++ " + role, [peer, role, "--dir", os.path.join(tmp, name), "--seconds", str(seconds), *args])

    def py(role, name, port, seconds=60):
        return Proc("python " + role, [sys.executable, me, "--py", role, os.path.join(tmp, name), str(port), str(seconds)])

    def pair(client, *others, timeout=60):
        out = client.wait(timeout)
        for o in others:
            o.kill()
        ok = "RESULT ok" in out
        detail = "" if ok else "\n".join(
            f"    [{p.name}] {line}" for p in (client, *others) for line in (p.out or "").splitlines()[-12:])
        return ok, detail

    def cpp_client_to_py_server():
        port = free_port()
        srv = py("echo-server", "py-srv", port)
        time.sleep(3)
        return pair(cpp("client", "c-cli", "--connect", f"127.0.0.1:{port}"), srv)

    def py_client_to_cpp_server():
        port = free_port()
        srv = cpp("echo", "c-srv", "--listen", str(port), seconds=60)
        time.sleep(1)
        return pair(py("client", "py-cli", port, 45), srv)

    def through_py_entry():
        port = free_port()
        entry = py("entry", "py-entry", port, 80)
        time.sleep(3)
        echo = cpp("echo", "c-echo", "--connect", f"127.0.0.1:{port}", seconds=70)
        time.sleep(1)
        return pair(cpp("client", "c-cli2", "--connect", f"127.0.0.1:{port}", seconds=55), echo, entry, timeout=70)

    def through_cpp_entry(size=64, tag="a"):
        port = free_port()
        entry = cpp("entry", "c-entry" + tag, "--listen", str(port), seconds=80)
        time.sleep(1)
        echo = cpp("echo", "c-echo" + tag, "--connect", f"127.0.0.1:{port}", seconds=70)
        time.sleep(1)
        cli = cpp("client", "c-cli" + tag, "--connect", f"127.0.0.1:{port}", "--size", str(size), seconds=60)
        return pair(cli, echo, entry, timeout=75)

    def dial_before_entry():
        port = free_port()
        cli = cpp("client", "c-early", "--connect", f"127.0.0.1:{port}", seconds=60)
        echo = cpp("echo", "c-echo-early", "--connect", f"127.0.0.1:{port}", seconds=70)
        time.sleep(4)  # both are dialing a port nobody listens on
        entry = cpp("entry", "c-entry-late", "--listen", str(port), seconds=80)
        return pair(cli, echo, entry, timeout=75)

    tests = [
        ("cpp-client-to-py-server", cpp_client_to_py_server, True),
        ("py-client-to-cpp-server", py_client_to_cpp_server, True),
        ("through-py-entry", through_py_entry, True),
        ("through-cpp-entry", through_cpp_entry, False),
        ("big-through-cpp-entry", lambda: through_cpp_entry(60000, "b"), False),
        ("dial-before-entry", dial_before_entry, False),
    ]
    only = os.environ.get("RNS_TCP_ONLY")
    failed = 0
    for name, fn, needs_rns in tests:
        if only and only != name:
            continue
        if needs_rns and not have_rns:
            print(f"SKIP {name} (the reference is not installed: pip install rns)")
            continue
        t0 = time.time()
        ok, detail = fn()
        print(f"{'PASS' if ok else 'FAIL'} {name} ({time.time() - t0:.1f} s)", flush=True)
        if not ok:
            print(detail)
            failed += 1
    print("all passed" if not failed else f"{failed} FAILED")
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--py":
        sys.exit(py_role(sys.argv[2], sys.argv[3], int(sys.argv[4]), int(sys.argv[5])))
    sys.exit(main())
