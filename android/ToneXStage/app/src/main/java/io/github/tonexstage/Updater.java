package io.github.tonexstage;

import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.net.ConnectivityManager;
import android.net.Network;
import android.net.NetworkCapabilities;

import org.json.JSONArray;
import org.json.JSONObject;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * Looks for newer releases on GitHub (firmware of the controller and this app) and fetches their files.
 * Everything goes over a network that has internet: not the Wi-Fi of the controller, which has none.
 */
final class Updater {
    static final String API = "https://api.github.com/repos/Evo609/ToneX-Stage-Controller/releases?per_page=30";
    static final String PAGE = "https://github.com/Evo609/ToneX-Stage-Controller/releases";
    static final String INSTALL_ACTION = "io.github.tonexstage.INSTALLED";

    interface Progress {
        void at(long done, long total);
    }

    static final class Asset {
        String name, url, sha;
        long size;
    }

    static final class Release {
        String tag, title, notes, page;
        int[] ver;
        final List<Asset> assets = new ArrayList<>();

        Asset ending(String suffix) {
            for (Asset a : assets)
                if (a.name.endsWith(suffix)) return a;
            return null;
        }

        Asset sums() {
            for (Asset a : assets)
                if (a.name.toUpperCase(Locale.ROOT).startsWith("SHA256SUMS")) return a;
            return null;
        }
    }

    private Updater() {}

    /** A network that reaches the internet (mobile data or the Wi-Fi at home), or null */
    @SuppressWarnings("deprecation")
    static Network internet(Context c) {
        ConnectivityManager m = c.getSystemService(ConnectivityManager.class);
        Network best = null;
        for (Network n : m.getAllNetworks()) {
            NetworkCapabilities nc = m.getNetworkCapabilities(n);
            if (nc == null || !nc.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                    || !nc.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED)) continue;
            // the Wi-Fi at home first: it costs no data
            if (nc.hasTransport(NetworkCapabilities.TRANSPORT_WIFI)) return n;
            best = n;
        }
        return best;
    }

    static List<Release> parse(String json) throws Exception {
        List<Release> out = new ArrayList<>();
        JSONArray all = new JSONArray(json);
        for (int i = 0; i < all.length(); i++) {
            JSONObject o = all.getJSONObject(i);
            if (o.optBoolean("draft") || o.optBoolean("prerelease")) continue;
            Release r = new Release();
            r.tag = o.optString("tag_name");
            r.title = o.optString("name", r.tag);
            r.notes = o.optString("body", "");
            r.page = o.optString("html_url", PAGE);
            r.ver = MainActivity.versionOf(r.tag);
            JSONArray as = o.optJSONArray("assets");
            for (int k = 0; as != null && k < as.length(); k++) {
                JSONObject a = as.getJSONObject(k);
                Asset x = new Asset();
                x.name = a.optString("name");
                x.url = a.optString("browser_download_url");
                x.size = a.optLong("size");
                String d = a.optString("digest", "");
                if (d.startsWith("sha256:")) x.sha = d.substring(7).toLowerCase(Locale.ROOT);
                if (!x.name.isEmpty() && x.url.startsWith("https://")) r.assets.add(x);
            }
            if (r.ver != null) out.add(r);
        }
        return out;
    }

    /** The highest version among the releases whose tag starts with the prefix ("tonex-ws43b-v", "app-v") */
    static Release newest(List<Release> list, String prefix) {
        Release best = null;
        for (Release r : list)
            if (r.tag.startsWith(prefix) && (best == null || compare(r.ver, best.ver) > 0)) best = r;
        return best;
    }

    static int compare(int[] a, int[] b) {
        for (int i = 0; i < 3; i++)
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return 0;
    }

    static String text(int[] v) {
        return v[0] + "." + v[1] + "." + v[2];
    }

    private static HttpURLConnection open(Network n, String url) throws IOException {
        HttpURLConnection c = (HttpURLConnection) n.openConnection(new URL(url));
        c.setConnectTimeout(10000);
        c.setReadTimeout(30000);
        c.setRequestProperty("User-Agent", "ToneX-Stage-App");
        c.setRequestProperty("Accept", "application/vnd.github+json, application/octet-stream, */*");
        int code = c.getResponseCode();
        if (code != 200) {
            c.disconnect();
            throw new IOException(code == 403 || code == 429
                    ? Ui.t("GitHub chwilowo odmawia (za dużo zapytań). Spróbuj za godzinę.", "GitHub refuses for a moment (too many requests). Try in an hour.")
                    : "HTTP " + code);
        }
        return c;
    }

    static String fetchText(Network n, String url) throws IOException {
        HttpURLConnection c = open(n, url);
        try (InputStream in = c.getInputStream()) {
            java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
            byte[] b = new byte[8192];
            for (int k; (k = in.read(b)) > 0; ) {
                out.write(b, 0, k);
                if (out.size() > 4_000_000) throw new IOException("too large");
            }
            return out.toString("UTF-8");
        } finally {
            c.disconnect();
        }
    }

    /** The sum of a file from a SHA256SUMS text: "hex  name" per line */
    static String sumFrom(String sums, String name) {
        for (String line : sums.split("\\r?\\n")) {
            String[] p = line.trim().split("\\s+");
            if (p.length < 2 || p[0].length() != 64) continue;
            String n = p[p.length - 1];
            if (n.startsWith("*")) n = n.substring(1);
            if (n.equals(name)) return p[0].toLowerCase(Locale.ROOT);
        }
        return null;
    }

    static File dir(Context c) {
        File d = new File(c.getCacheDir(), "update");
        d.mkdirs();
        return d;
    }

    /** The file of a release, if it was fetched and checked before (it is renamed only after the check) */
    static File cached(Context c, Asset a) {
        File f = new File(dir(c), a.name);
        return f.isFile() && (a.size <= 0 || f.length() == a.size) ? f : null;
    }

    /** Fetches the file, checks its SHA-256 against the release, and keeps it only when it matches */
    static File download(Context c, Network n, Release r, Asset a, Progress p) throws Exception {
        String want = a.sha;
        if (want == null && r.sums() != null) want = sumFrom(fetchText(n, r.sums().url), a.name);
        if (want == null)
            throw new IOException(Ui.t("Wydanie nie ma sumy kontrolnej tego pliku, więc go nie pobieram.",
                    "The release has no checksum for this file, so I do not fetch it."));
        File d = dir(c);
        File[] old = d.listFiles();
        if (old != null) for (File f : old) f.delete();   // one update at a time
        File part = new File(d, a.name + ".part");
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        HttpURLConnection con = open(n, a.url);
        try (InputStream in = con.getInputStream(); OutputStream out = new FileOutputStream(part)) {
            long total = con.getContentLengthLong() > 0 ? con.getContentLengthLong() : a.size, done = 0;
            byte[] b = new byte[32768];
            for (int k; (k = in.read(b)) > 0; ) {
                out.write(b, 0, k);
                md.update(b, 0, k);
                done += k;
                if (p != null) p.at(done, Math.max(total, done));
            }
        } catch (Exception e) {
            part.delete();
            throw e;
        } finally {
            con.disconnect();
        }
        StringBuilder got = new StringBuilder();
        for (byte x : md.digest()) got.append(String.format(Locale.ROOT, "%02x", x));
        if (!got.toString().equals(want)) {
            part.delete();
            throw new IOException(Ui.t("Suma kontrolna się nie zgadza. Plik odrzucony.", "The checksum does not match. The file was discarded."));
        }
        File ok = new File(d, a.name);
        if (!part.renameTo(ok)) throw new IOException("rename");
        return ok;
    }

    /** Hands the APK to the installer of Android; the result comes to INSTALL_ACTION */
    static void install(Context c, File apk) throws IOException {
        PackageInstaller pi = c.getPackageManager().getPackageInstaller();
        int id = pi.createSession(new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL));
        try (PackageInstaller.Session s = pi.openSession(id)) {
            try (OutputStream out = s.openWrite("app.apk", 0, apk.length()); InputStream in = new FileInputStream(apk)) {
                byte[] b = new byte[32768];
                for (int k; (k = in.read(b)) > 0; ) out.write(b, 0, k);
                s.fsync(out);
            }
            Intent i = new Intent(INSTALL_ACTION).setPackage(c.getPackageName());
            PendingIntent pending = PendingIntent.getBroadcast(c, id, i, PendingIntent.FLAG_UPDATE_CURRENT | PendingIntent.FLAG_MUTABLE);
            s.commit(pending.getIntentSender());
        }
    }
}
