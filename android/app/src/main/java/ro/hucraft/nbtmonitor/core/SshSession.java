// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// one SSH session with the head unit
package ro.hucraft.nbtmonitor.core;

import com.jcraft.jsch.ChannelExec;
import com.jcraft.jsch.JSch;
import com.jcraft.jsch.JSchException;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.nio.charset.StandardCharsets;

public final class SshSession implements Session {
    private static final int CONNECT_MS = 20000;

    private com.jcraft.jsch.Session ssh;
    private String localAddress;

    // keeps what fits the limit and remembers that there was more
    private static final class Capped extends ByteArrayOutputStream {
        private final int limit;
        volatile boolean over;

        Capped(int limit) {
            this.limit = limit;
        }

        @Override
        public synchronized void write(byte[] data, int from, int length) {
            if (size() + length > limit) over = true;
            else super.write(data, from, length);
        }
    }

    // the head unit's SSH server is an old one, so old algorithms are offered after the present ones
    private static void offer(com.jcraft.jsch.Session ssh, String name, String old) {
        ssh.setConfig(name, ssh.getConfig(name) + "," + old);
    }

    public static SshSession connect(String host, int port, String password) throws UserError {
        SshSession session = new SshSession();
        try {
            session.open(host, port, password);
        } catch (JSchException error) {
            String why = String.valueOf(error.getMessage());
            if (why.startsWith("Auth")) throw new UserError("Wrong password.");
            throw new UserError("Cannot reach " + host + ":" + port + " (" + why
                + "). Check the cable and the ignition.");
        }
        return session;
    }

    private void open(String host, int port, String password) throws JSchException {
        ssh = new JSch().getSession("root", host, port);
        ssh.setPassword(password.getBytes(StandardCharsets.UTF_8));
        ssh.setConfig("StrictHostKeyChecking", "no");
        ssh.setConfig("PreferredAuthentications", "password");
        offer(ssh, "server_host_key", "ssh-rsa");
        offer(ssh, "kex", "diffie-hellman-group14-sha1,diffie-hellman-group1-sha1,diffie-hellman-group-exchange-sha1");
        offer(ssh, "cipher.s2c", "aes128-cbc,aes256-cbc,3des-cbc");
        offer(ssh, "cipher.c2s", "aes128-cbc,aes256-cbc,3des-cbc");
        offer(ssh, "mac.s2c", "hmac-sha1");
        offer(ssh, "mac.c2s", "hmac-sha1");
        ssh.setSocketFactory(new com.jcraft.jsch.SocketFactory() {
            public Socket createSocket(String to, int at) throws IOException {
                Socket socket = new Socket();
                socket.connect(new InetSocketAddress(to, at), CONNECT_MS);
                localAddress = socket.getLocalAddress().getHostAddress();
                return socket;
            }

            public InputStream getInputStream(Socket socket) throws IOException {
                return socket.getInputStream();
            }

            public OutputStream getOutputStream(Socket socket) throws IOException {
                return socket.getOutputStream();
            }
        });
        ssh.setServerAliveInterval(15000);
        ssh.connect(CONNECT_MS);
    }

    private static UserError lost() {
        return new UserError("The connection to the head unit was lost.");
    }

    @Override
    public Answer run(String command, byte[] input, int seconds, int limit) throws UserError {
        ChannelExec channel = null;
        try {
            channel = (ChannelExec) ssh.openChannel("exec");
            Capped out = new Capped(limit);
            Capped err = new Capped(limit);
            channel.setCommand(command);
            channel.setInputStream(new ByteArrayInputStream(input));
            channel.setOutputStream(out);
            channel.setErrStream(err);
            channel.connect(CONNECT_MS);
            waitFor(channel, command, seconds);
            if (out.over) throw new UserError("The answer was too large for: " + command);
            return new Answer(channel.getExitStatus(), out.toByteArray(), err.toByteArray());
        } catch (JSchException error) {
            if (!ssh.isConnected()) throw lost();
            throw new UserError("The head unit refused the command: " + error.getMessage());
        } finally {
            if (channel != null) channel.disconnect();
        }
    }

    private void waitFor(ChannelExec channel, String command, int seconds) throws UserError {
        long end = System.nanoTime() + seconds * 1_000_000_000L;
        while (!channel.isClosed()) {
            if (!ssh.isConnected()) throw lost();
            if (System.nanoTime() > end) throw new UserError("The head unit did not answer in time: " + command);
            try {
                Thread.sleep(10);
            } catch (InterruptedException error) {
                Thread.currentThread().interrupt();
                throw lost();
            }
        }
        if (!ssh.isConnected()) throw lost();
    }

    @Override
    public boolean alive() {
        return ssh.isConnected();
    }

    @Override
    public void close() {
        ssh.disconnect();
    }

    @Override
    public String localAddress() {
        return localAddress;
    }
}
