// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// the car gateway's ENET protocol: a length, a message kind, then sender, target and the request
package ro.hucraft.nbtmonitor.core;

import java.io.DataInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.SocketTimeoutException;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;

public final class Gateway {
    private static final int DIAGNOSTIC = 0x01, IDENTIFY = 0x11, ALIVE_ASKED = 0x12, ALIVE_ANSWER = 0x13;
    private static final byte[] HARD_RESET = {(byte) 0xF4, 0x63, 0x11, 0x01};

    private Gateway() {
    }

    static byte[] frame(int kind, byte[] body) {
        return ByteBuffer.allocate(6 + body.length).putInt(body.length).putShort((short) kind).put(body).array();
    }

    // every address that answers: more than one means more than one car on the cable
    public static List<String> find(String localAddress, String broadcast, int port, int waitMs) {
        Set<String> found = new LinkedHashSet<>();
        try (DatagramSocket socket = new DatagramSocket(new InetSocketAddress(localAddress, 0))) {
            socket.setBroadcast(true);
            byte[] ask = frame(IDENTIFY, new byte[0]);
            socket.send(new DatagramPacket(ask, ask.length, InetAddress.getByName(broadcast), port));
            long end = System.nanoTime() + waitMs * 1_000_000L;
            for (long left = waitMs; left > 0; left = (end - System.nanoTime()) / 1_000_000L) {
                DatagramPacket answer = new DatagramPacket(new byte[512], 512);
                socket.setSoTimeout((int) left);
                socket.receive(answer);
                found.add(answer.getAddress().getHostAddress());
            }
        } catch (IOException end) {
            // the wait is over, or the link refused: what answered so far counts
        }
        return new ArrayList<>(found);
    }

    public static void reset(String gateway, String localAddress, int port, int waitMs) throws UserError {
        try (Socket socket = new Socket()) {
            socket.bind(new InetSocketAddress(localAddress, 0));
            socket.connect(new InetSocketAddress(gateway, port), waitMs);
            socket.setSoTimeout(waitMs);
            talk(new DataInputStream(socket.getInputStream()), socket.getOutputStream());
        } catch (SocketTimeoutException error) {
            throw new UserError("The gateway did not answer.");
        } catch (IOException error) {
            throw new UserError("Cannot talk to the gateway: " + error.getMessage());
        }
    }

    private static void talk(DataInputStream in, OutputStream out) throws IOException, UserError {
        byte[] request = frame(DIAGNOSTIC, HARD_RESET);
        out.write(request);
        int busy = 0;
        while (true) {
            int length = in.readInt();
            int kind = in.readUnsignedShort();
            if (length < 0 || length > 4096) throw new UserError("Bad answer from the gateway.");
            byte[] body = new byte[length];
            in.readFully(body);
            if (kind == ALIVE_ASKED) out.write(frame(ALIVE_ANSWER, new byte[] {(byte) 0xF4}));
            if (kind != DIAGNOSTIC || length <= 2) continue;
            int first = body[2] & 255;
            int second = length > 3 ? body[3] & 255 : -1;
            int third = length > 4 ? body[4] & 255 : -1;
            if (first == 0x51 && second == 0x01) return;
            if (first == 0x7F && third == 0x78) continue;
            if (first == 0x7F && third == 0x21 && ++busy <= 3) {
                pause(250);
                out.write(request);
                continue;
            }
            throw new UserError("The head unit refused the restart. Hold the volume button for 20 seconds.");
        }
    }

    private static void pause(int ms) {
        try {
            Thread.sleep(ms);
        } catch (InterruptedException error) {
            Thread.currentThread().interrupt();
        }
    }
}
