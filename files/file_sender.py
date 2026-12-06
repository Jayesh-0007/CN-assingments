import argparse, hashlib, os, socket, struct, time

META, DATA, ACK, END = 1, 2, 3, 4
CHUNK, TIMEOUT, MAX_RETRIES = 1400, 0.5, 20
HDR = struct.Struct("!Bi")


def send_reliably(sock, dest, pkt, expect_seq, stats):
    for attempt in range(MAX_RETRIES):
        sock.sendto(pkt, dest)
        if attempt:
            stats["retx"] += 1
            print(f"  timeout -> retransmit seq={expect_seq}")
        try:
            while True:
                data, _ = sock.recvfrom(64)
                if len(data) >= 5:
                    t, s = HDR.unpack(data[:5])
                    if t == ACK and s == expect_seq:
                        return
        except socket.timeout:
            pass
    raise RuntimeError(f"No ACK for seq={expect_seq}. Receiver running? Firewall open?")


def sender(a):
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(("0.0.0.0", 0))
    sock.settimeout(TIMEOUT)
    dest = (a.host, a.port)
    print(f"Sending from UDP port {sock.getsockname()[1]} to {dest}")
    for path in a.files:
        data = open(path, "rb").read()
        name = os.path.basename(path)
        md5 = hashlib.md5(data).hexdigest()
        total = (len(data) + CHUNK - 1) // CHUNK
        stats = {"retx": 0}
        print(f"\n== {name}: {len(data)} bytes, {total} packets, MD5={md5}")
        t0 = time.time()
        meta = HDR.pack(META, -1) + f"{name}|{len(data)}|{total}|{md5}".encode()
        send_reliably(sock, dest, meta, -1, stats)
        for seq in range(total):
            chunk = data[seq * CHUNK:(seq + 1) * CHUNK]
            send_reliably(sock, dest, HDR.pack(DATA, seq) + chunk, seq, stats)
            if (seq + 1) % 200 == 0 or seq + 1 == total:
                print(f"  sent {seq + 1}/{total} ({(seq + 1) * 100 // total}%)")
        send_reliably(sock, dest, HDR.pack(END, total), total, stats)
        dt = max(time.time() - t0, 1e-9)
        print(f"  DONE {name} in {dt:.2f}s ({len(data) / 1024 / dt:.1f} KB/s), retransmissions={stats['retx']}")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description="UDP file SENDER")
    p.add_argument("--host", default="127.0.0.1", help="receiver IP")
    p.add_argument("--port", type=int, default=9000)
    p.add_argument("--files", nargs="+", required=True)
    sender(p.parse_args())