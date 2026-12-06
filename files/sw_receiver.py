#!/usr/bin/env python3
"""Q4 - Go-Back-N / Selective Repeat RECEIVER (UDP)."""
import argparse, random, socket, time


def log(role, msg):
    t = time.time()
    print(f"[{time.strftime('%H:%M:%S')}.{int(t * 1000) % 1000:03d}] {role:8s} {msg}", flush=True)


def run_receiver(a):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", a.port))
    N = a.window
    drop_once = {int(x) for x in a.drop_seqs.split(",") if x.strip()}
    expected, buf = 0, {}
    log("RECEIVER", f"listening on UDP {a.port}, mode={a.mode.upper()}, window={N}")

    def ack(addr, n, note=""):
        sock.sendto(f"ACK|{n}".encode(), addr)
        log("RECEIVER", f"SEND ACK {n} {note}")

    while True:
        data, addr = sock.recvfrom(2048)
        parts = data.decode().split("|", 2)
        if parts[0] == "FIN":
            sock.sendto(b"FINACK|0", addr)
            log("RECEIVER", "FIN received, closing")
            break
        seq = int(parts[1])
        if seq in drop_once:                               # deterministic loss (first copy only)
            drop_once.discard(seq)
            log("RECEIVER", f"X  DROPPED DATA seq={seq} (simulated loss)")
            continue
        if random.random() < a.loss:                       # random loss
            log("RECEIVER", f"X  DROPPED DATA seq={seq} (random loss)")
            continue

        if a.mode == "gbn":
            if seq == expected:
                log("RECEIVER", f"DELIVER seq={seq}")
                expected += 1
                ack(addr, seq)
            else:
                log("RECEIVER", f"DISCARD out-of-order seq={seq} (expected {expected})")
                if expected > 0:
                    ack(addr, expected - 1, "(duplicate ACK)")
        else:
            if expected <= seq < expected + N:
                buf[seq] = parts[2]
                log("RECEIVER", f"BUFFER seq={seq}")
                ack(addr, seq)
                while expected in buf:
                    log("RECEIVER", f"DELIVER seq={expected} (in order)")
                    del buf[expected]
                    expected += 1
            elif expected - N <= seq < expected:           # already delivered, ACK was lost
                ack(addr, seq, "(re-ACK old packet)")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description="Sliding window RECEIVER (Go-Back-N / Selective Repeat over UDP)")
    p.add_argument("--mode", choices=["gbn", "sr"], default="gbn")
    p.add_argument("--port", type=int, default=9000)
    p.add_argument("--window", type=int, default=4)
    p.add_argument("--loss", type=float, default=0.0, help="random loss probability")
    p.add_argument("--drop-seqs", default="", help="e.g. 2,6 : drop first copy of these seqs")
    run_receiver(p.parse_args())
