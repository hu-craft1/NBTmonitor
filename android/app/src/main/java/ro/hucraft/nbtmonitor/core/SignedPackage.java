// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// a script update: a jar signed with the same key as the app; nothing unsigned is taken from it
package ro.hucraft.nbtmonitor.core;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.security.cert.Certificate;
import java.security.cert.CertificateEncodingException;
import java.util.Arrays;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.Map;
import java.util.jar.JarEntry;
import java.util.jar.JarFile;

public final class SignedPackage {
    private static final int LARGEST = 32 * 1024 * 1024;

    private SignedPackage() {
    }

    // every file of the package, or nothing at all if one of them is not signed by the given certificate
    public static Map<String, byte[]> open(File jar, byte[] certificate) throws UserError {
        Map<String, byte[]> files = new HashMap<>();
        int left = LARGEST;
        try (JarFile archive = new JarFile(jar, true)) {
            Enumeration<JarEntry> entries = archive.entries();
            while (entries.hasMoreElements()) {
                JarEntry entry = entries.nextElement();
                String name = entry.getName();
                if (entry.isDirectory() || name.startsWith("META-INF/")) continue;
                if (name.contains("/") || files.containsKey(name)) throw new UserError("This is not a script update.");
                byte[] data = read(archive.getInputStream(entry), left);
                left -= data.length;
                // the signer of an entry is known only once all of it has been read
                if (!signedBy(entry.getCertificates(), certificate)) {
                    throw new UserError("The update is not signed with this app's key.");
                }
                files.put(name, data);
            }
        } catch (IOException | SecurityException | CertificateEncodingException error) {
            throw new UserError("The update file is damaged.");
        }
        return files;
    }

    private static byte[] read(InputStream in, int most) throws IOException, UserError {
        try (InputStream open = in) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] part = new byte[65536];
            for (int n = open.read(part); n >= 0; n = open.read(part)) {
                if (out.size() + n > most) throw new UserError("The update file is too large.");
                out.write(part, 0, n);
            }
            return out.toByteArray();
        }
    }

    private static boolean signedBy(Certificate[] signers, byte[] certificate) throws CertificateEncodingException {
        if (signers == null) return false;
        for (Certificate signer : signers) {
            if (Arrays.equals(signer.getEncoded(), certificate)) return true;
        }
        return false;
    }
}
