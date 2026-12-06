#!/usr/bin/env python3
"""Q7 - UDP file RECEIVER."""
import argparse, hashlib, os, random, socket, struct, time

META, DATA, ACK, END = 1, 2, 3, 4
CHUNK, TIMEOUT, MAX_RETRIES = 1400, 0.5, 20
HDR = struct.Struct("!Bi")


def receiver(a):
    os.makedirs(a.out, exist_ok=True)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", a.port))
    print(f"Receiver listening on UDP {a.port}, saving to {os.path.abspath(a.out)}"
          + (f", simulated loss={a.loss}" if a.loss else ""))
    f = md = name = want_md5 = None
    expected = total = 0
    t0 = 0

    def ack(addr, seq):
        sock.sendto(HDR.pack(ACK, seq), addr)

    while True:
        data, addr = sock.recvfrom(2048)
        if len(data) < 5:
            continue
        typ, seq = HDR.unpack(data[:5])
        if a.loss and random.random() < a.loss:
            print(f"  X dropped type={typ} seq={seq} (simulated loss)")
            continue
        body = data[5:]
        if typ == META:
            n, size, tot, m = body.decode().split("|")
            n = os.path.basename(n)
            if not (f and expected == 0 and n == name):        # not a duplicate META
                if f: f.close()
                name, total, want_md5 = n, int(tot), m
                f = open(os.path.join(a.out, name), "wb")
                md, expected, t0 = hashlib.md5(), 0, time.time()
                print(f"\n== Receiving {name} ({size} bytes, {total} packets) from {addr[0]}:{addr[1]}")
            ack(addr, -1)
        elif typ == DATA and f:
            if seq == expected:
                f.write(body); md.update(body); expected += 1
                if expected % 200 == 0:
                    print(f"  received {expected}/{total}")
                ack(addr, seq)
            elif seq < expected:
                ack(addr, seq)                                  # duplicate: re-ACK
        elif typ == END:
            ack(addr, seq)
            if f:
                f.close(); f = None
                got = md.hexdigest()
                ok = expected == total and got == want_md5
                print(f"  {name} saved in {time.time() - t0:.2f}s -> integrity {'OK' if ok else 'FAILED'} (MD5 {got})")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description="UDP file RECEIVER")
    p.add_argument("--port", type=int, default=9000)
    p.add_argument("--out", default="received")
    p.add_argument("--loss", type=float, default=0.0)
    receiver(p.parse_args())
