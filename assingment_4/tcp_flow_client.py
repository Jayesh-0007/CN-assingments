#!/usr/bin/env python3
"""TCP flow-control demo - FAST SENDER. send() blocks whenever the receiver's window is 0."""
import argparse, socket, time

p = argparse.ArgumentParser()
p.add_argument("--host", default="127.0.0.1")
p.add_argument("--port", type=int, default=9100)
p.add_argument("--bytes", type=int, default=60000)
p.add_argument("--chunk", type=int, default=1024)
p.add_argument("--sndbuf", type=int, default=4096)
a = p.parse_args()

s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, a.sndbuf)
s.connect((a.host, a.port))
print("Connected. Sending as fast as possible...")
sent, t0 = 0, time.time()
while sent < a.bytes:
    t1 = time.time()
    s.sendall(b"A" * a.chunk)
    sent += a.chunk
    blocked = time.time() - t1
    print(f"[{time.time() - t0:6.2f}s] sent {sent:6d} bytes" +
          (f"   <-- BLOCKED {blocked:.2f}s (receiver window full)" if blocked > 0.3 else ""),
          flush=True)
s.close()
print("Done.")
