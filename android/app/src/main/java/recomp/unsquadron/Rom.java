package recomp.unsquadron;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Reads the player's own ROM file (plain or in a zip), checks it and keeps a copy in the app's private folder. */
final class Rom {
    /** The same values as rom_identity.txt; build_apk.sh stops when they differ. */
    static final String FILE = "U.N. Squadron (USA).sfc";
    static final String SHA256 = "0b155a54b6134601fc0791252a63ca73efd522667c3d6fd7a44f5b3c500039d7";
    static final int SIZE = 1048576;

    private static final int LIMIT = 16 * 1024 * 1024;

    private Rom() { }

    /** The bare game image, or null when this is not the game we know. */
    static byte[] find(InputStream in) throws IOException {
        byte[] all = readAll(in);
        if (all.length > 4 && all[0] == 'P' && all[1] == 'K' && all[2] == 3 && all[3] == 4) {
            try (ZipInputStream zip = new ZipInputStream(new java.io.ByteArrayInputStream(all))) {
                for (ZipEntry e; (e = zip.getNextEntry()) != null; ) {
                    String n = e.getName().toLowerCase(Locale.ROOT);
                    if (e.isDirectory() || !(n.endsWith(".sfc") || n.endsWith(".smc"))) continue;
                    byte[] rom = check(readAll(zip));
                    if (rom != null) return rom;
                }
            }
            return null;
        }
        return check(all);
    }

    static byte[] check(byte[] data) {
        if (data.length == SIZE + 512) data = Arrays.copyOfRange(data, 512, data.length);   // copier header
        return data.length == SIZE && SHA256.equals(sha256(data)) ? data : null;
    }

    /** Written beside the final name first, so that a half-written file is never taken for the game. */
    static void store(byte[] rom, File target) throws IOException {
        File part = new File(target.getPath() + ".part");
        try (FileOutputStream out = new FileOutputStream(part)) {
            out.write(rom);
            out.getFD().sync();
        }
        if (!part.renameTo(target)) throw new IOException("cannot rename " + part.getName());
    }

    private static byte[] readAll(InputStream in) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buffer = new byte[65536];
        for (int n; (n = in.read(buffer)) > 0; ) {
            if (out.size() + n > LIMIT) throw new IOException("file too large");
            out.write(buffer, 0, n);
        }
        return out.toByteArray();
    }

    private static String sha256(byte[] data) {
        try {
            StringBuilder s = new StringBuilder();
            for (byte b : MessageDigest.getInstance("SHA-256").digest(data)) s.append(String.format(Locale.ROOT, "%02x", b));
            return s.toString();
        } catch (java.security.NoSuchAlgorithmException e) {
            throw new IllegalStateException(e);
        }
    }
}
