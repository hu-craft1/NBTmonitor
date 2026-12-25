// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// drives the phone's program side from a test: one request a line in, one answer a line out
import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import org.json.JSONObject;
import ro.hucraft.nbtmonitor.core.Gateway;
import ro.hucraft.nbtmonitor.core.Jobs;
import ro.hucraft.nbtmonitor.core.Payload;
import ro.hucraft.nbtmonitor.core.Restart;
import ro.hucraft.nbtmonitor.core.UserError;

public class Runner {
    private static void say(String kind, Object value) {
        System.out.println(kind + " " + value);
        System.out.flush();
    }

    private static Jobs.Host host(Path payload, Path logs) {
        return new Jobs.Host() {
            public Payload.Source payload() {
                return name -> Files.readAllBytes(payload.resolve(name));
            }

            public void event(String name, JSONObject data) {
                say("E", data);
            }

            public String saveLogs(Map<String, byte[]> found) throws UserError {
                try {
                    Files.createDirectories(logs);
                    for (Map.Entry<String, byte[]> log : found.entrySet()) {
                        Files.write(logs.resolve(log.getKey()), log.getValue());
                    }
                    return logs.toString();
                } catch (IOException error) {
                    throw new UserError(error.getMessage());
                }
            }
        };
    }

    // arguments: the folder of the build, a folder for logs, the port of the pretend gateway
    public static void main(String[] args) throws IOException {
        int port = Integer.parseInt(args[2]);
        Restart.Car car = new Restart.Car() {
            public List<String> gateways(String localAddress) {
                return Arrays.asList("127.0.0.1");
            }

            public void reset(String gateway, String localAddress) throws UserError {
                Gateway.reset(gateway, localAddress, port, 2000);
            }
        };
        Jobs jobs = new Jobs(host(Paths.get(args[0]), Paths.get(args[1])), car);
        BufferedReader in = new BufferedReader(new InputStreamReader(System.in, StandardCharsets.UTF_8));
        for (String line = in.readLine(); line != null; line = in.readLine()) {
            JSONObject request = new JSONObject(line);
            say("R", jobs.answer(request.getString("name"), request.optJSONObject("input")));
        }
        jobs.drop();
    }
}
