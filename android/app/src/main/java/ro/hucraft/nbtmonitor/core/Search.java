// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// looking for the head unit's SSH server on the cable, where every address starts with 169.254
package ro.hucraft.nbtmonitor.core;

import java.io.IOException;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

public final class Search {
    public static final String USUAL = "169.254.199.99";
    private static final int[] PORTS = {22, 31};

    private Search() {
    }

    // an SSH server speaks first, with a line that starts with "SSH-"
    static boolean speaksSsh(String host, int port) {
        try (Socket socket = new Socket()) {
            socket.connect(new InetSocketAddress(host, port), 1500);
            socket.setSoTimeout(1500);
            byte[] first = new byte[4];
            int got = 0;
            int n = 0;
            while (got < 4 && n >= 0) {
                n = socket.getInputStream().read(first, got, 4 - got);
                got += Math.max(n, 0);
            }
            return got == 4 && "SSH-".equals(new String(first, StandardCharsets.ISO_8859_1));
        } catch (IOException silent) {
            return false;
        }
    }

    private static InetSocketAddress firstOf(List<String> hosts) throws InterruptedException {
        ExecutorService pool = Executors.newFixedThreadPool(64);
        try {
            List<InetSocketAddress> asked = new ArrayList<>();
            List<Future<Boolean>> answers = new ArrayList<>();
            for (String host : hosts) {
                for (int port : PORTS) {
                    asked.add(InetSocketAddress.createUnresolved(host, port));
                    answers.add(pool.submit(() -> speaksSsh(host, port)));
                }
            }
            for (int i = 0; i < answers.size(); i++) {
                try {
                    if (answers.get(i).get()) return asked.get(i);
                } catch (ExecutionException ignored) {
                    // a probe that failed found nothing
                }
            }
            return null;
        } finally {
            pool.shutdownNow();
        }
    }

    // the usual address first, then the block around it: a phone cannot list the neighbours it has heard
    public static InetSocketAddress find() {
        List<String> block = new ArrayList<>();
        for (int i = 1; i < 255; i++) {
            String host = "169.254.199." + i;
            if (!host.equals(USUAL)) block.add(host);
        }
        try {
            InetSocketAddress usual = firstOf(java.util.Arrays.asList(USUAL));
            return usual != null ? usual : firstOf(block);
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
            return null;
        }
    }
}
