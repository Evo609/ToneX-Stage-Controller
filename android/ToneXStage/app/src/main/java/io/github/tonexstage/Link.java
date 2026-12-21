package io.github.tonexstage;

import android.content.Context;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;
import android.net.NetworkRequest;
import android.net.wifi.WifiNetworkSpecifier;
import android.os.Handler;
import android.os.Looper;
import android.os.PatternMatcher;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/**
 * The Wi-Fi of the controller, asked for as a local network: Android keeps mobile data for everything else,
 * so the phone stays online while it talks to the controller.
 */
final class Link {
    static final String ADDRESS = "http://192.168.4.1";

    interface Listener {
        void onLinkUp();
        void onLinkDown(String why);

        /** The search ran out of time (the request was not answered): the listener may try again. */
        default void onSearchFailed(String why) {
            onLinkDown(why);
        }
    }

    interface Reply {
        void done(String text, String error);
    }

    interface Progress {
        void sent(long done, long total);
    }

    private final Context context;
    private final ConnectivityManager manager;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final ExecutorService polling = Executors.newSingleThreadExecutor();
    private final ExecutorService commands = Executors.newSingleThreadExecutor();
    private final ExecutorService transfers = Executors.newSingleThreadExecutor();
    private ConnectivityManager.NetworkCallback callback;
    private volatile Network network;
    private Listener listener;
    private int timeoutMs = 60000;

    /** How long one request for the network waits before it gives up. */
    void setTimeout(int ms) {
        timeoutMs = ms;
    }

    Link(Context c) {
        context = c.getApplicationContext();
        manager = (ConnectivityManager) context.getSystemService(Context.CONNECTIVITY_SERVICE);
    }

    boolean up() {
        return network != null;
    }

    /** Asks Android for the network of the controller; it finds it and joins it on its own. */
    void connect(String ssid, String password, Listener l) {
        Journal.add("request by name: " + ssid + ", waits " + timeoutMs / 1000 + " s");
        WifiNetworkSpecifier.Builder spec = new WifiNetworkSpecifier.Builder().setSsid(ssid);
        if (password != null && password.length() >= 8)
            spec.setWpa2Passphrase(password);
        request(spec.build(), l);
    }

    /**
     * Manual: Android shows its own list of the networks nearby (no location permission needed),
     * the user picks the network of the controller there.
     */
    void choose(String password, Listener l) {
        choose("", password, l);
    }

    /** The same list, only the networks whose name starts with the given text (the controller's own). */
    void choose(String prefix, String password, Listener l) {
        Journal.add("request by list of Android, names starting with '" + prefix + "', waits " + timeoutMs / 1000 + " s");
        WifiNetworkSpecifier.Builder spec = new WifiNetworkSpecifier.Builder()
                .setSsidPattern(new PatternMatcher(prefix, PatternMatcher.PATTERN_PREFIX));
        if (password != null && password.length() >= 8)
            spec.setWpa2Passphrase(password);
        request(spec.build(), l);
    }

    private void request(WifiNetworkSpecifier spec, Listener l) {
        listener = l;
        disconnect();
        NetworkRequest request = new NetworkRequest.Builder()
                .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                .setNetworkSpecifier(spec)
                .build();
        callback = watcher();
        try {
            manager.requestNetwork(request, callback, timeoutMs);
        } catch (RuntimeException e) {
            callback = null;
            Journal.add("request refused by Android: " + e);
            main.post(() -> l.onLinkDown(e.getMessage()));
        }
    }

    /**
     * The Wi-Fi the phone is on already (joined in the settings, or left from before): if the controller answers
     * there, it is used as it is. found(false) when no Wi-Fi network of the phone has the controller.
     */
    void useCurrent(Listener l, java.util.function.Consumer<Boolean> found) {
        listener = l;
        disconnect();
        transfers.execute(() -> {
            Network hit = null;
            for (Network n : manager.getAllNetworks()) {
                NetworkCapabilities c = manager.getNetworkCapabilities(n);
                if (c == null || !c.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) continue;
                try {
                    HttpURLConnection h = (HttpURLConnection) n.openConnection(new URL(ADDRESS + "/stage/state"));
                    h.setConnectTimeout(1500);
                    h.setReadTimeout(2000);
                    h.setRequestProperty("X-Panel", "app");
                    if (h.getResponseCode() == 200 && read(h).contains("\"slot\"")) {
                        hit = n;
                        break;
                    }
                } catch (Exception ignored) {
                }
            }
            final Network n = hit;
            Journal.add("current Wi-Fi networks of the phone: " + (n == null ? "the controller does not answer on any" : "the controller answers"));
            main.post(() -> {
                if (n == null) {
                    found.accept(false);
                    return;
                }
                // follow the network: told when it goes
                callback = watcher();
                watched = callback;
                try {
                    manager.registerNetworkCallback(new NetworkRequest.Builder()
                            .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                            .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                            .build(), callback);
                } catch (RuntimeException e) {
                    callback = null;
                }
                adopt(n);
                found.accept(true);
            });
        });
    }

    private void adopt(Network n) {
        if (n.equals(network)) return;
        network = n;
        // the WebView of the panel uses the network of the process
        manager.bindProcessToNetwork(n);
        main.post(() -> { if (listener != null) listener.onLinkUp(); });
    }

    private ConnectivityManager.NetworkCallback watcher() {
        return new ConnectivityManager.NetworkCallback() {
            @Override
            public void onAvailable(Network n) {
                Journal.add("network available" + (requested(this) ? " (requested)" : " (watched)"));
                // a watched (not requested) callback hears of every Wi-Fi: only the requested one is adopted
                if (requested(this)) adopt(n);
            }

            @Override
            public void onLost(Network n) {
                Journal.add("network lost" + (n.equals(network) ? " (the one in use)" : ""));
                if (n.equals(network)) {
                    network = null;
                    manager.bindProcessToNetwork(null);
                    main.post(() -> { if (listener != null) listener.onLinkDown(Ui.t("Połączenie utracone", "Connection lost")); });
                }
            }

            @Override
            public void onUnavailable() {
                Journal.add("request ran out of time: network of the controller not found");
                main.post(() -> { if (listener != null) listener.onSearchFailed(Ui.t(
                        "Nie znaleziono sieci sterownika. Włącz go ponownie: Wi-Fi działa 3 minuty od włączenia.",
                        "The network of the controller was not found. Switch it on again: its Wi-Fi runs for 3 minutes after start.")); });
            }
        };
    }

    private ConnectivityManager.NetworkCallback watched;

    private boolean requested(ConnectivityManager.NetworkCallback c) {
        return c != watched;
    }

    void disconnect() {
        if (callback != null) {
            try {
                manager.unregisterNetworkCallback(callback);
            } catch (RuntimeException ignored) {
            }
            callback = null;
        }
        watched = null;
        if (network != null)
            manager.bindProcessToNetwork(null);
        network = null;
    }

    private HttpURLConnection open(String path, int timeout) throws IOException {
        Network n = network;
        if (n == null)
            throw new IOException(Ui.t("Brak połączenia", "Not connected"));
        HttpURLConnection c = (HttpURLConnection) n.openConnection(new URL(ADDRESS + path));
        c.setConnectTimeout(4000);
        c.setReadTimeout(timeout);
        c.setUseCaches(false);
        c.setRequestProperty("X-Panel", "app");
        return c;
    }

    private static String read(HttpURLConnection c) throws IOException {
        int code = c.getResponseCode();
        InputStream in = code < 400 ? c.getInputStream() : c.getErrorStream();
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] buffer = new byte[8192];
        if (in != null) {
            for (int n; (n = in.read(buffer)) > 0; )
                out.write(buffer, 0, n);
            in.close();
        }
        String text = out.toString(StandardCharsets.UTF_8.name());
        if (code >= 400)
            throw new IOException(text.isEmpty() ? "HTTP " + code : text);
        return text;
    }

    private void deliver(Reply r, String text, String error) {
        if (r != null)
            main.post(() -> r.done(text, error));
    }

    /** The state, asked again and again: one at a time, an old one is never answered after a new one. */
    void state(Reply r) {
        polling.execute(() -> {
            try {
                HttpURLConnection c = open("/stage/state", 3000);
                deliver(r, read(c), null);
            } catch (Exception e) {
                deliver(r, null, String.valueOf(e.getMessage()));
            }
        });
    }

    void get(String path, int timeout, Reply r) {
        transfers.execute(() -> {
            try {
                deliver(r, read(open(path, timeout)), null);
            } catch (Exception e) {
                deliver(r, null, String.valueOf(e.getMessage()));
            }
        });
    }

    // commands not sent yet, by what they set: a newer one replaces an older one that waits
    private final Map<String, String> waiting = new LinkedHashMap<>();
    private boolean sending;

    /** What a command sets: "s 3" the preset, "p 18 64" parameter 18, "b 2 1" block 2, "g 4 7" the picture of preset 4 */
    private static String key(String text) {
        String[] w = text.split(" ");
        if (w.length >= 3 && (w[0].equals("p") || w[0].equals("b") || w[0].equals("g")))
            return w[0] + " " + w[1];
        if (w[0].equals("s")) return "s";
        return text;
    }

    /**
     * A command of the panel: "s 3" selects preset 4, "b 2 1" switches block 2 on. One is sent at a time and only the
     * latest of each kind: taps faster than the controller answers skip the presets in between instead of queueing up.
     */
    void command(String text) {
        synchronized (waiting) {
            waiting.put(key(text), text);
            if (sending) return;
            sending = true;
        }
        commands.execute(this::sendWaiting);
    }

    private void sendWaiting() {
        while (true) {
            String text;
            synchronized (waiting) {
                Iterator<Map.Entry<String, String>> it = waiting.entrySet().iterator();
                if (!it.hasNext()) {
                    sending = false;
                    return;
                }
                text = it.next().getValue();
                it.remove();
            }
            try {
                HttpURLConnection c = open("/stage/set", 3000);
                c.setRequestMethod("POST");
                c.setDoOutput(true);
                byte[] body = text.getBytes(StandardCharsets.UTF_8);
                c.setFixedLengthStreamingMode(body.length);
                try (OutputStream o = c.getOutputStream()) {
                    o.write(body);
                }
                read(c);
            } catch (Exception ignored) {
                // the next state shows what the controller has
            }
        }
    }

    /**
     * A command sent at once, with its outcome: done("ok", null) when the controller took it, done(null, "refused: ...")
     * when it answered with an error (a firmware without the command), done(null, "lost: ...") when the connection
     * went before an answer, as it does when the command switches the Wi-Fi off.
     */
    void send(String text, Reply r) {
        commands.execute(() -> {
            HttpURLConnection c = null;
            try {
                c = open("/stage/set", 3000);
                c.setRequestMethod("POST");
                c.setDoOutput(true);
                byte[] body = text.getBytes(StandardCharsets.UTF_8);
                c.setFixedLengthStreamingMode(body.length);
                try (OutputStream o = c.getOutputStream()) {
                    o.write(body);
                }
                int code = c.getResponseCode();
                if (code >= 400) {
                    String why;
                    try {
                        why = read(c);
                    } catch (IOException e) {
                        why = String.valueOf(e.getMessage());
                    }
                    deliver(r, null, "refused: " + (why == null || why.isEmpty() ? "HTTP " + code : why));
                } else {
                    deliver(r, "ok", null);
                }
            } catch (Exception e) {
                deliver(r, null, "lost: " + e.getMessage());
            }
        });
    }

    void post(String path, byte[] body, int timeout, Progress p, Reply r) {
        transfers.execute(() -> {
            try {
                HttpURLConnection c = open(path, timeout);
                c.setRequestMethod("POST");
                c.setDoOutput(true);
                c.setRequestProperty("Content-Type", "application/octet-stream");
                c.setFixedLengthStreamingMode(body.length);
                try (OutputStream o = c.getOutputStream()) {
                    int chunk = 4096;
                    for (int at = 0; at < body.length; at += chunk) {
                        o.write(body, at, Math.min(chunk, body.length - at));
                        final long done = Math.min(at + chunk, body.length);
                        if (p != null)
                            main.post(() -> p.sent(done, body.length));
                    }
                }
                deliver(r, read(c), null);
            } catch (Exception e) {
                deliver(r, null, String.valueOf(e.getMessage()));
            }
        });
    }
}
