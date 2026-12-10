"""Listen on a Reticulum entry point and print every hormiga.members announce's app data:
what a stranger on the network sees of Hormiga (tests/rns_members_e2e.sh). Needs the
reference Reticulum (pip install rns).

    rns_observer.py <dir> <entry port> <seconds>
"""
import os
import sys
import time

import RNS

d, port, seconds = sys.argv[1], int(sys.argv[2]), float(sys.argv[3])
os.makedirs(d, exist_ok=True)
with open(os.path.join(d, "config"), "w") as f:
    f.write(f"""[reticulum]
  enable_transport = No
  share_instance = No
  panic_on_interface_error = Yes
[logging]
  loglevel = 1
[interfaces]
  [[Entry]]
    type = TCPClientInterface
    enabled = yes
    target_host = 127.0.0.1
    target_port = {port}
""")
RNS.Reticulum(configdir=d, loglevel=RNS.LOG_ERROR)


class Handler:
    aspect_filter = "hormiga.members"

    def received_announce(self, destination_hash, announced_identity, app_data):
        print("ANNOUNCE", destination_hash.hex(), (app_data or b"").decode("utf-8", "replace"), flush=True)


RNS.Transport.register_announce_handler(Handler())
print("OBSERVING", flush=True)
time.sleep(seconds)
