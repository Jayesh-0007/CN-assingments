import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.nio.file.*;
import java.security.MessageDigest;

/**
 * UDP file sender (Berkeley sockets via java.net.DatagramSocket).
 * Usage: java FileSender <receiverIP> <port> <file1> [file2 ...]
 *
 * Packet layout (big-endian):
 *   byte type | int seq | payload
 *   META(1): seq=-1, UTF name, long size, int totalChunks, UTF md5
 *   DATA(2): seq=0..total-1, raw file bytes (max 1400)
 *   ACK (3): seq echoed back by the receiver
 *   END (4): seq=totalChunks
 * Reliability: stop-and-wait (send, wait for ACK, retransmit on timeout).
 */
public class FileSender {
    static final byte META = 1, DATA = 2, ACK = 3, END = 4;
    static final int CHUNK = 1400, TIMEOUT_MS = 500, MAX_RETRIES = 20;
    static int retransmissions;

    public static void main(String[] args) throws Exception {
        if (args.length < 3) {
            System.out.println("Usage: java FileSender <receiverIP> <port> <file1> [file2 ...]");
            return;
        }
        InetAddress host = InetAddress.getByName(args[0]);
        int port = Integer.parseInt(args[1]);
        try (DatagramSocket sock = new DatagramSocket()) {
            sock.setSoTimeout(TIMEOUT_MS);
            System.out.println("Sending from local UDP port " + sock.getLocalPort() + " to " + host + ":" + port);
            for (int i = 2; i < args.length; i++) sendFile(sock, host, port, Paths.get(args[i]));
        }
    }

    static void sendFile(DatagramSocket sock, InetAddress host, int port, Path path) throws Exception {
        byte[] data = Files.readAllBytes(path);
        String name = path.getFileName().toString();
        String md5 = hex(MessageDigest.getInstance("MD5").digest(data));
        int total = (data.length + CHUNK - 1) / CHUNK;
        retransmissions = 0;
        System.out.printf("%n== %s : %d bytes, %d packets, MD5=%s%n", name, data.length, total, md5);
        long t0 = System.nanoTime();

        ByteArrayOutputStream bos = new ByteArrayOutputStream();
        DataOutputStream dos = new DataOutputStream(bos);
        dos.writeByte(META); dos.writeInt(-1);
        dos.writeUTF(name); dos.writeLong(data.length); dos.writeInt(total); dos.writeUTF(md5);
        sendReliably(sock, host, port, bos.toByteArray(), -1);

        for (int seq = 0; seq < total; seq++) {
            int off = seq * CHUNK, len = Math.min(CHUNK, data.length - off);
            ByteBuffer bb = ByteBuffer.allocate(5 + len);
            bb.put(DATA).putInt(seq).put(data, off, len);
            sendReliably(sock, host, port, bb.array(), seq);
            if ((seq + 1) % 200 == 0 || seq + 1 == total)
                System.out.printf("  sent %d/%d packets (%d%%)%n", seq + 1, total, (seq + 1) * 100 / total);
        }
        sendReliably(sock, host, port, ByteBuffer.allocate(5).put(END).putInt(total).array(), total);

        double secs = (System.nanoTime() - t0) / 1e9;
        System.out.printf("  DONE %s in %.2fs (%.1f KB/s), retransmissions=%d%n",
                name, secs, data.length / 1024.0 / Math.max(secs, 1e-9), retransmissions);
    }

    static void sendReliably(DatagramSocket sock, InetAddress host, int port, byte[] pkt, int expectSeq) throws IOException {
        DatagramPacket out = new DatagramPacket(pkt, pkt.length, host, port);
        byte[] buf = new byte[16];
        for (int attempt = 0; attempt < MAX_RETRIES; attempt++) {
            sock.send(out);
            if (attempt > 0) {
                retransmissions++;
                System.out.println("  timeout -> retransmit seq=" + expectSeq);
            }
            try {
                while (true) {
                    DatagramPacket in = new DatagramPacket(buf, buf.length);
                    sock.receive(in);
                    if (in.getLength() >= 5) {
                        ByteBuffer bb = ByteBuffer.wrap(in.getData(), 0, in.getLength());
                        if (bb.get() == ACK && bb.getInt() == expectSeq) return;
                    }
                }
            } catch (SocketTimeoutException e) { /* loop and resend */ }
        }
        throw new IOException("No ACK from receiver for seq=" + expectSeq + " (is the receiver running / firewall open?)");
    }

    static String hex(byte[] b) {
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format("%02x", x));
        return s.toString();
    }
}
