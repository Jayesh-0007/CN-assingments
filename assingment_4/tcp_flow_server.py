#!/usr/bin/env python3
"""
TCP flow-control demo - SLOW RECEIVER.
Small receive buffer + pause before reading + slow reads  =>  advertised window
shrinks to 0 (Wireshark: [TCP ZeroWindow]) and later re-opens ([TCP Window Update]).
"""
import argparse, socket, time

p = argparse.ArgumentParser()
p.add_argument("--port", type=int, default=9100)
p.add_argument("--rcvbuf", type=int, default=4096, help="receive buffer (bytes)")
p.add_argument("--read-size", type=int, default=512, help="bytes read per recv()")
p.add_argument("--delay", type=float, default=0.2, help="sleep after each read (s)")
p.add_argument("--initial-pause", type=float, default=5, help="don't read for N s after accept")
a = p.parse_args()

s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
s.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, a.rcvbuf)   # must be set BEFORE listen/accept
s.bind(("0.0.0.0", a.port))
s.listen(1)
print(f"Server listening on {a.port}, SO_RCVBUF={s.getsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF)}")
conn, addr = s.accept()
print(f"Connected: {addr}. Not reading for {a.initial_pause}s -> receive window will fill up")
time.sleep(a.initial_pause)

total, t0 = 0, time.time()
while True:
    data = conn.recv(a.read_size)
    if not data:
        break
    total += len(data)
    print(f"[{time.time() - t0:6.2f}s] read {len(data)} bytes, total={total}", flush=True)
    time.sleep(a.delay)
print(f"Done. Received {total} bytes in {time.time() - t0:.1f}s")
conn.close()
