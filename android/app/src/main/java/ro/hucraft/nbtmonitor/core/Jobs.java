// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 HUCraft
// what the window can ask for, apart from Android so that it can be tested: the same as installer/jobs.js
package ro.hucraft.nbtmonitor.core;

import java.net.InetSocketAddress;
import java.util.Map;
import org.json.JSONException;
import org.json.JSONObject;

public final class Jobs {
    // what the program around this gives: the files of the build, events for the window and a place for logs
    public interface Host {
        Payload.Source payload();

        void event(String name, JSONObject data);

        String saveLogs(Map<String, byte[]> logs) throws UserError;
    }

    private final Host host;
    private final Restart.Car car;
    private volatile Session session;

    public Jobs(Host host, Restart.Car car) {
        this.host = host;
        this.car = car;
    }

    public Session session() {
        return session;
    }

    private Unit unit() throws UserError {
        if (session == null) throw new UserError("You are not connected to the head unit.");
        return new Unit(session);
    }

    private Payload payload() throws UserError {
        return Payload.load(host.payload());
    }

    public void drop() {
        Session open = session;
        session = null;
        if (open != null) open.close();
    }

    private JSONObject state() throws UserError, JSONException {
        Status status = Status.of(unit(), payload());
        JSONObject flags = new JSONObject();
        for (Map.Entry<String, Boolean> flag : status.flags.entrySet()) flags.put(flag.getKey(), flag.getValue());
        return new JSONObject().put("state", status.state)
            .put("current", status.current == null ? JSONObject.NULL : status.current).put("flags", flags);
    }

    private JSONObject connect(JSONObject input) throws UserError, JSONException {
        drop();
        session = SshSession.connect(input.getString("host"), input.optInt("port", 22), input.optString("password"));
        String removal = Install.finishRemoval(unit());
        return new JSONObject().put("removal", removal == null ? JSONObject.NULL : removal).put("status", state());
    }

    private void install() throws UserError {
        Install.install(unit(), payload(), (text, done, total) -> {
            try {
                host.event("progress", new JSONObject().put("text", text).put("done", done).put("total", total));
            } catch (JSONException impossible) {
                throw new IllegalStateException(impossible);
            }
        });
    }

    // the value of one request; a failure with a message for the person is a UserError
    public Object ask(String name, JSONObject input) throws UserError, JSONException {
        switch (name) {
            case "build": {
                Payload build = payload();
                return new JSONObject().put("version", build.version).put("built", build.built);
            }
            case "search": {
                InetSocketAddress found = Search.find();
                if (found == null) return JSONObject.NULL;
                return new JSONObject().put("host", found.getHostName()).put("port", found.getPort());
            }
            case "connect":
                return connect(input);
            case "disconnect":
                drop();
                return JSONObject.NULL;
            case "status":
                return state();
            case "install":
                install();
                return state();
            case "remove": {
                String outcome = Install.askRemoval(unit());
                return new JSONObject().put("outcome", outcome).put("status", state());
            }
            case "restart":
                Restart.restart(unit(), session.localAddress(), car);
                drop();
                return JSONObject.NULL;
            case "logs": {
                String where = host.saveLogs(Status.logs(unit()));
                return new org.json.JSONArray().put(where);
            }
            default:
                throw new UserError("Unknown request: " + name);
        }
    }

    // never throws: the answer the window expects, {value} or {error}
    public JSONObject answer(String name, JSONObject input) {
        try {
            try {
                return new JSONObject().put("value", ask(name, input));
            } catch (UserError error) {
                return new JSONObject().put("error", error.getMessage());
            } catch (JSONException error) {
                return new JSONObject().put("error", "Unexpected error: " + error.getMessage());
            } catch (RuntimeException error) {
                return new JSONObject().put("error", "Unexpected error: " + error);
            }
        } catch (JSONException impossible) {
            throw new IllegalStateException(impossible);
        }
    }
}
