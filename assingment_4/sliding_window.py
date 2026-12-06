#!/usr/bin/env python3
"""
Sliding Window Protocol simulator over UDP (peer to peer).
Modes : Go-Back-N (gbn) and Selective Repeat (sr)
Roles : sender / receiver   (run each in its own terminal)

Packet formats (plain text so Wireshark shows them readably):
    DATA|<seq>|<payload>     sender   -> receiver
    ACK|<n>                  receiver -> sender
                               GBN: cumulative ACK  (everything up to n received)
                               SR : individual ACK  (only packet n received)
    FIN|0  /  FINACK|0       connection close handshake

Packet loss is simulated at the RECEIVER (it receives the packet, so Wireshark
captures it, but pretends it never arrived). That makes the loss visible in the trace.
"""
import argparse, random, socket, time


def log(role, msg):
    t = time.time()
    print(f"[{time.strftime('%H:%M:%S')}.{int(t * 1000) % 1000:03d}] {role:8s} {msg}", flush=True)


# --------------------------------------------------------------------------- sender
def run_sender(a):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", a.sender_port))
    dest = (a.host, a.port)
    total, N, TO = a.packets, a.window, a.timeout

    def send(seq, retx=False):
        sock.sendto(f"DATA|{seq}|Message number {seq}".encode(), dest)
        log("SENDER", f"{'RETRANSMIT' if retx else 'SEND      '} DATA seq={seq}")

    def get_ack(wait):
        sock.settimeout(max(wait, 0.001))
        data, _ = sock.recvfrom(2048)
        kind, val = data.decode().split("|")[:2]
        return kind, int(val)

    base = nxt = 0
    if a.mode == "gbn":
        timer = None
        while base < total:
            while nxt < base + N and nxt < total:          # fill the window
                send(nxt)
                if base == nxt:
                    timer = time.time()
                nxt += 1
            log("SENDER", f"window=[{base}..{min(base + N, total) - 1}] nextseq={nxt}")
            try:
                kind, ack = get_ack(timer + TO - time.time())
                log("SENDER", f"RECV ACK {ack} (cumulative)")
                if ack >= base:                            # slide window
                    base = ack + 1
                    timer = time.time() if base < nxt else None
            except socket.timeout:
                log("SENDER", f"*** TIMEOUT -> Go-Back-N: resend {base}..{nxt - 1}")
                for s in range(base, nxt):
                    send(s, True)
                timer = time.time()
    else:  # selective repeat
        acked, sent_at = set(), {}
        while base < total:
            while nxt < base + N and nxt < total:
                send(nxt)
                sent_at[nxt] = time.time()
                nxt += 1
            log("SENDER", f"window=[{base}..{min(base + N, total) - 1}] acked={sorted(acked)}")
            pending = [sent_at[s] + TO for s in range(base, nxt) if s not in acked]
            wait = (min(pending) - time.time()) if pending else 0.001
            try:
                kind, n = get_ack(wait)
                log("SENDER", f"RECV ACK {n} (individual)")
                if base <= n < nxt:
                    acked.add(n)
                    while base in acked:                   # slide past contiguous ACKs
                        base += 1
            except socket.timeout:
                pass
            now = time.time()
            for s in range(base, nxt):                     # per-packet timers
                if s not in acked and now - sent_at[s] >= TO:
                    log("SENDER", f"*** TIMEOUT seq={s} -> Selective Repeat: resend only {s}")
                    send(s, True)
                    sent_at[s] = now

    for _ in range(5):                                     # close
        sock.sendto(b"FIN|0", dest)
        try:
            sock.settimeout(TO)
            data, _ = sock.recvfrom(2048)
            if data.startswith(b"FINACK"):
                break
        except socket.timeout:
            pass
    log("SENDER", f"DONE - all {total} packets delivered ({a.mode.upper()})")


# ------------------------------------------------------------------------- receiver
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
    p = argparse.ArgumentParser(description="Go-Back-N / Selective Repeat over UDP")
    p.add_argument("role", choices=["sender", "receiver"])
    p.add_argument("--mode", choices=["gbn", "sr"], default="gbn")
    p.add_argument("--host", default="127.0.0.1", help="receiver IP (used by sender)")
    p.add_argument("--port", type=int, default=9000, help="receiver UDP port")
    p.add_argument("--sender-port", type=int, default=9001)
    p.add_argument("--window", type=int, default=4)
    p.add_argument("--packets", type=int, default=12)
    p.add_argument("--timeout", type=float, default=1.0)
    p.add_argument("--loss", type=float, default=0.0, help="random loss probability at receiver")
    p.add_argument("--drop-seqs", default="", help="e.g. 2,6 : drop first copy of these seqs")
    a = p.parse_args()
    run_sender(a) if a.role == "sender" else run_receiver(a)
