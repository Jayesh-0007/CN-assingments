import java.io.*;
import java.net.*;
import java.nio.ByteBuffer;
import java.nio.file.*;
import java.security.MessageDigest;
import java.util.Random;

/**
 * UDP file receiver.
 * Usage: java FileReceiver [port=9000] [outputDir=received] [lossProbability=0.0]
 * lossProbability (e.g. 0.1) makes the receiver ignore that fraction of packets,
 * so retransmissions can be demonstrated in Wireshark.
 */
public class FileReceiver {
    static final byte META = 1, DATA = 2, ACK = 3, END = 4;

    public static void main(String[] args) throws Exception {
        int port = args.length > 0 ? Integer.parseInt(args[0]) : 9000;
        Path dir = Paths.get(args.length > 1 ? args[1] : "received");
        double loss = args.length > 2 ? Double.parseDouble(args[2]) : 0.0;
        Files.createDirectories(dir);

        DatagramSocket sock = new DatagramSocket(port);
        System.out.println("Receiver listening on UDP port " + port + ", saving to " + dir.toAbsolutePath()
                + (loss > 0 ? ", simulated loss=" + loss : ""));
        byte[] buf = new byte[2048];
        Random rnd = new Random();

        OutputStream out = null;
        MessageDigest md = null;
        String name = null, expectMd5 = null;
        int expected = 0, total = 0;
        long size = 0, t0 = 0;

        while (true) {
            DatagramPacket p = new DatagramPacket(buf, buf.length);
            sock.receive(p);
            if (p.getLength() < 5) continue;
            ByteBuffer bb = ByteBuffer.wrap(p.getData(), 0, p.getLength());
            byte type = bb.get();
            int seq = bb.getInt();
            if (loss > 0 && rnd.nextDouble() < loss) {
                System.out.println("  X dropped packet type=" + type + " seq=" + seq + " (simulated loss)");
                continue;
            }

            if (type == META) {
                DataInputStream in = new DataInputStream(new ByteArrayInputStream(p.getData(), 5, p.getLength() - 5));
                String newName = Paths.get(in.readUTF()).getFileName().toString();   // strip any path
                long newSize = in.readLong();
                int newTotal = in.readInt();
                String newMd5 = in.readUTF();
                if (!(out != null && expected == 0 && newName.equals(name))) {       // not a duplicate META
                    if (out != null) out.close();
                    name = newName; size = newSize; total = newTotal; expectMd5 = newMd5;
                    out = new BufferedOutputStream(Files.newOutputStream(dir.resolve(name)));
                    md = MessageDigest.getInstance("MD5");
                    expected = 0; t0 = System.nanoTime();
                    System.out.printf("%n== Receiving %s (%d bytes, %d packets) from %s:%d%n",
                            name, size, total, p.getAddress().getHostAddress(), p.getPort());
                }
                ack(sock, p, -1);

            } else if (type == DATA && out != null) {
                if (seq == expected) {
                    int len = p.getLength() - 5;
                    out.write(p.getData(), 5, len);
                    md.update(p.getData(), 5, len);
                    expected++;
                    if (expected % 200 == 0) System.out.println("  received " + expected + "/" + total);
                    ack(sock, p, seq);
                } else if (seq < expected) {
                    ack(sock, p, seq);                        // duplicate: our ACK was lost, re-ACK
                }                                              // seq > expected: ignore (stop-and-wait)

            } else if (type == END) {
                ack(sock, p, seq);
                if (out != null) {
                    out.close(); out = null;
                    String got = hex(md.digest());
                    double secs = (System.nanoTime() - t0) / 1e9;
                    boolean ok = expected == total && got.equals(expectMd5);
                    System.out.printf("  %s saved in %.2fs -> integrity %s (MD5 %s)%n",
                            name, secs, ok ? "OK" : "FAILED", got);
                }
            }
        }
    }

    static String hex(byte[] b) {
        StringBuilder s = new StringBuilder();
        for (byte x : b) s.append(String.format("%02x", x));
        return s.toString();
    }

    static void ack(DatagramSocket sock, DatagramPacket from, int seq) throws IOException {
        byte[] a = ByteBuffer.allocate(5).put(ACK).putInt(seq).array();
        sock.send(new DatagramPacket(a, a.length, from.getAddress(), from.getPort()));
    }
}
