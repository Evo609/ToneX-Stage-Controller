package io.github.tonexstage;

import android.content.Context;
import android.os.Build;

import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Locale;

/** A short log of the connection kept in memory (never the password), to copy when something does not connect. */
final class Journal {
    private static final ArrayList<String> LINES = new ArrayList<>();
    private static final SimpleDateFormat TIME = new SimpleDateFormat("HH:mm:ss.SSS", Locale.US);

    private Journal() {
    }

    static synchronized void add(String text) {
        if (LINES.size() >= 600)
            LINES.subList(0, 150).clear();
        LINES.add(TIME.format(new Date()) + "  " + text);
    }

    static synchronized String dump(Context c) {
        StringBuilder b = new StringBuilder();
        String app = "?";
        try {
            app = c.getPackageManager().getPackageInfo(c.getPackageName(), 0).versionName;
        } catch (Exception ignored) {
        }
        b.append("ToneX Stage ").append(app).append(" · Android ").append(Build.VERSION.RELEASE)
                .append(" (API ").append(Build.VERSION.SDK_INT).append(") · ")
                .append(Build.MANUFACTURER).append(' ').append(Build.MODEL).append('\n');
        for (String l : LINES)
            b.append(l).append('\n');
        return b.toString();
    }
}
