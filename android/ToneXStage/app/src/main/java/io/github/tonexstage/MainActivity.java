package io.github.tonexstage;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.content.SharedPreferences;
import android.content.pm.ActivityInfo;
import android.content.pm.PackageInstaller;
import android.content.pm.PackageManager;
import android.content.res.ColorStateList;
import android.content.res.Configuration;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.net.Network;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.text.InputType;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.WindowManager;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.SeekBar;
import android.widget.ScrollView;
import android.widget.Switch;
import android.widget.TextView;

import org.json.JSONArray;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public final class MainActivity extends Activity implements Link.Listener, StageView.Actions, BlockEditor.Actions {
    static final String EXTRA_CONNECT = "connect";
    private static final int PICK_FIRMWARE = 11, SAVE_BACKUP = 12, OPEN_BACKUP = 13, PERMISSIONS = 14;
    private static final String[] AMPS = { "JCM", "Silverface", "ToneX Amp Black", "5150", "Ampeg Chrome", "Fender Tweed Big",
            "Fender Hot Rod", "Mesa Boogie Dual", "Elegant Blue", "Modern White Plexi", "Roland Jazz", "Orange OR120",
            "Modern Black Plexi", "Fender Twin", "BA500", "Mesa Mark Wood", "Mesa Mark V", "JTM", "JB Dumble", "Jet City",
            "AC30", "EVH", "ToneX Amp Red", "Friedman", "Supro", "Diezel", "White Modern", "Wood Amp" };

    private final Handler main = new Handler(Looper.getMainLooper());
    private Link link;
    private SharedPreferences prefs;
    private Rig rig;
    private int failures;
    private boolean resumed, busy, stageMode;
    private int tab;
    private String backupText;
    // the preset chosen on the phone, until the controller reports it: a state asked for before shows the old one
    private int pendingSlot = -1;
    private long pendingUntil;
    // the same for effects switched here: block id -> on, and until when it wins over the state
    private final java.util.Map<Integer, Boolean> pendingOn = new java.util.HashMap<>();
    private final java.util.Map<Integer, Long> pendingOnUntil = new java.util.HashMap<>();
    // set when the user went to the Wi-Fi settings of the phone to join the controller there
    private boolean fromWifiSettings;
    // the Wi-Fi of the controller was switched off from here: its going is no error
    private boolean wifiOff;

    private FrameLayout root;
    private LinearLayout connected;
    private FrameLayout content;
    private LinearLayout tabs;
    private TextView statusLine;
    private View connectScreen;
    private TextView connectButton, connectInfo;
    private int connectGen, tries, reconnects;
    private boolean forceMode, reconnectPending;
    private final TextView[] steps = new TextView[3];
    private StageView stage;
    private WebView panel;
    private LinearLayout setlistBox;
    private LinearLayout toolsBox;
    private TextView versionLine;
    private BlockEditor editor;
    // the models and parameters of the blocks, from /stage/catalog; null: the firmware has none
    private Catalog catalog;
    private boolean catalogLoading, catalogMissing;

    // ---------------------------------------------------------------- start

    @Override
    protected void onCreate(Bundle saved) {
        super.onCreate(saved);
        Ui.init(this);
        prefs = getSharedPreferences("stage", MODE_PRIVATE);
        link = new Link(this);
        root = new FrameLayout(this);
        root.setBackgroundColor(Ui.BG);
        // Edge-to-edge is enforced (target 35+): the system bars are transparent, so the content keeps clear of them
        root.setOnApplyWindowInsetsListener((v, insets) -> {
            android.graphics.Insets i = insets.getInsets(WindowInsets.Type.systemBars()
                    | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime());
            v.setPadding(i.left, i.top, i.right, i.bottom);
            return WindowInsets.CONSUMED;
        });
        setContentView(root);
        registerBack();
        IntentFilter installed = new IntentFilter(Updater.INSTALL_ACTION);
        if (Build.VERSION.SDK_INT >= 33) registerReceiver(installResult, installed, Context.RECEIVER_NOT_EXPORTED);
        else registerReceiver(installResult, installed);
        buildConnect();
        buildConnected();
        editor = new BlockEditor(this, this);
        root.addView(editor);
        showConnect(null);
        applyOptions();
        if (getIntent().getBooleanExtra(EXTRA_CONNECT, false) || prefs.getBoolean("auto", true))
            main.postDelayed(this::startConnect, 300);
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        if (intent.getBooleanExtra(EXTRA_CONNECT, false) && !link.up())
            startConnect();
    }

    @Override
    protected void onResume() {
        super.onResume();
        resumed = true;
        if (reconnectPending && !link.up() && !fromWifiSettings) {
            reconnectPending = false;
            main.postDelayed(() -> {
                if (!link.up() && !busy && resumed) startConnect();
            }, 800);
        }
        if (fromWifiSettings && !link.up()) {
            fromWifiSettings = false;
            connecting();
            link.useCurrent(this, found -> {
                if (!found) showConnect(Ui.t(
                        "Telefon nie jest w sieci sterownika albo sterownik nie odpowiada. Połącz się z jego siecią Wi-Fi i wróć.",
                        "The phone is not on the network of the controller, or it does not answer. Join its Wi-Fi and come back."));
            });
        }
        poll();
    }

    @Override
    protected void onPause() {
        super.onPause();
        resumed = false;
    }

    @Override
    protected void onDestroy() {
        if (Build.VERSION.SDK_INT >= 33 && backCallback != null)
            getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback(backCallback);
        try {
            unregisterReceiver(installResult);
        } catch (RuntimeException ignored) {
        }
        link.disconnect();
        super.onDestroy();
    }

    /** Back: leaves Stage mode, goes back in the panel, otherwise sends the app to the background. */
    private boolean handleBack() {
        if (editor != null && editor.open()) {
            editor.close();
            return true;
        }
        if (stageMode) {
            setStageMode(false);
            return true;
        }
        if (tab == 2 && panel != null && panel.canGoBack()) {
            panel.goBack();
            return true;
        }
        return false;
    }

    // Apps targeting Android 16+ get predictive back: onBackPressed() is no longer called on Android 13+
    private android.window.OnBackInvokedCallback backCallback;

    private void registerBack() {
        if (Build.VERSION.SDK_INT < 33) return;
        backCallback = () -> { if (!handleBack()) moveTaskToBack(true); };
        getOnBackInvokedDispatcher().registerOnBackInvokedCallback(
                android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT, backCallback);
    }

    @Override
    public void onBackPressed() {   // Android 10 to 12
        if (!handleBack())
            super.onBackPressed();
    }

    private void applyOptions() {
        if (prefs.getBoolean("awake", true) || stageMode)
            getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        else
            getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        int o = prefs.getInt("orientation", 0);
        setRequestedOrientation(o == 1 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_PORTRAIT
                : o == 2 ? ActivityInfo.SCREEN_ORIENTATION_SENSOR_LANDSCAPE : ActivityInfo.SCREEN_ORIENTATION_UNSPECIFIED);
        if (stage != null)
            stage.setVibrate(prefs.getBoolean("vibrate", true));
    }

    // ---------------------------------------------------------------- connecting

    private void buildConnect() {
        LinearLayout c = Ui.column(this);
        c.setGravity(Gravity.CENTER_HORIZONTAL);
        c.setPadding(Ui.dp(this, 28), Ui.dp(this, 56), Ui.dp(this, 28), Ui.dp(this, 24));
        TextView brand = Ui.label(this, "ToneX Stage");
        brand.setLetterSpacing(0.25f);
        c.addView(brand);
        TextView title = Ui.text(this, Ui.t("Sterownik", "Controller"), 30, Ui.TEXT, true);
        title.setPadding(0, Ui.dp(this, 8), 0, 0);
        c.addView(title);

        // one big button, as the ring of light on the mock-up
        FrameLayout ring = new FrameLayout(this);
        GradientDrawable halo = new GradientDrawable();
        halo.setShape(GradientDrawable.OVAL);
        halo.setColor(0xFF140B06);
        halo.setStroke(Ui.dp(this, 2), 0xFF3A2A20);
        ring.setBackground(halo);
        connectButton = Ui.text(this, Ui.t("POŁĄCZ", "CONNECT"), 22, 0xFF111111, true);
        connectButton.setLetterSpacing(0.1f);
        connectButton.setGravity(Gravity.CENTER);
        GradientDrawable dot = new GradientDrawable();
        dot.setShape(GradientDrawable.OVAL);
        dot.setColor(Ui.ACCENT);
        Ui.pressable(connectButton, dot);
        connectButton.setOnClickListener(v -> startConnect(true));
        int big = Ui.dp(this, 170);
        ring.addView(connectButton, new FrameLayout.LayoutParams(big, big, Gravity.CENTER));
        LinearLayout.LayoutParams rp = new LinearLayout.LayoutParams(Ui.dp(this, 214), Ui.dp(this, 214));
        rp.topMargin = Ui.dp(this, 44);
        c.addView(ring, rp);

        LinearLayout list = Ui.column(this);
        list.setPadding(0, Ui.dp(this, 28), 0, 0);
        String[] names = { Ui.t("Szukam sieci sterownika", "Looking for the controller"),
                Ui.t("Łączę (dane komórkowe zostają włączone)", "Joining (mobile data stays on)"),
                Ui.t("Otwieram Scenę", "Opening the Stage") };
        for (int i = 0; i < 3; i++) {
            steps[i] = Ui.text(this, names[i], 15, Ui.OFF, true);
            steps[i].setPadding(0, Ui.dp(this, 9), 0, Ui.dp(this, 9));
            list.addView(steps[i]);
        }
        c.addView(list);
        connectInfo = Ui.text(this, "", 14, Ui.MUTED, false);
        connectInfo.setGravity(Gravity.CENTER);
        connectInfo.setLineSpacing(0, 1.3f);
        c.addView(connectInfo, Ui.wide(this, 18));

        // manual: another network name, or the controller joined in the Wi-Fi settings
        LinearLayout manual = Ui.row(this);
        TextView pick = Ui.text(this, Ui.t("WYBIERZ SIEĆ", "CHOOSE NETWORK"), 12, Ui.ACCENT, true);
        pick.setGravity(Gravity.CENTER);
        pick.setPadding(Ui.dp(this, 8), Ui.dp(this, 14), Ui.dp(this, 8), Ui.dp(this, 14));
        pick.setOnClickListener(v -> chooseNetwork());
        manual.addView(pick, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        TextView settings = Ui.text(this, Ui.t("WI-FI TELEFONU", "PHONE WI-FI"), 12, Ui.ACCENT, true);
        settings.setGravity(Gravity.CENTER);
        settings.setPadding(Ui.dp(this, 8), Ui.dp(this, 14), Ui.dp(this, 8), Ui.dp(this, 14));
        settings.setOnClickListener(v -> openWifiSettings());
        manual.addView(settings, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        c.addView(manual, Ui.wide(this, 18));
        LinearLayout second = Ui.row(this);
        TextView upd = Ui.text(this, Ui.t("SPRAWDŹ AKTUALIZACJE", "CHECK FOR UPDATES"), 12, Ui.ACCENT, true);
        upd.setGravity(Gravity.CENTER);
        upd.setPadding(Ui.dp(this, 8), Ui.dp(this, 10), Ui.dp(this, 8), Ui.dp(this, 14));
        upd.setOnClickListener(v -> {
            if (!fetching && !busy) withInternet(this::checkJob, this::showUpdatesDialog);
        });
        second.addView(upd, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        TextView logButton = Ui.text(this, Ui.t("KOPIUJ LOG", "COPY LOG"), 12, Ui.ACCENT, true);
        logButton.setGravity(Gravity.CENTER);
        logButton.setPadding(Ui.dp(this, 8), Ui.dp(this, 10), Ui.dp(this, 8), Ui.dp(this, 14));
        logButton.setOnClickListener(v -> copyLog());
        second.addView(logButton, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        c.addView(second, Ui.wide(this, 0));
        ScrollView s = new ScrollView(this);
        s.setFillViewport(true);
        s.addView(c);
        connectScreen = s;
        root.addView(s);
    }

    private void setStep(int done) {
        for (int i = 0; i < 3; i++) {
            steps[i].setTextColor(i < done ? Ui.TEXT : i == done ? Ui.ACCENT : Ui.OFF);
            steps[i].setText((i < done ? "✓  " : i == done ? "•  " : "    ") + steps[i].getText().toString().replaceFirst("^[✓•]?\\s*", ""));
        }
    }

    private void showConnect(String why) {
        showConnect(why, why != null);
    }

    private void showConnect(String why, boolean error) {
        connectScreen.setVisibility(View.VISIBLE);
        connected.setVisibility(View.GONE);
        setStageMode(false);
        connectButton.setText(Ui.t("POŁĄCZ", "CONNECT"));
        connectButton.setEnabled(true);
        connectButton.setAlpha(1f);
        for (TextView t : steps) { t.setTextColor(Ui.OFF); }
        connectInfo.setTextColor(error ? Ui.BAD : Ui.MUTED);
        connectInfo.setText(why != null ? why : Ui.t(
                "Włącz sterownik i stuknij.\nWi-Fi sterownika działa 3 minuty od włączenia, a połączone zostaje dopóki trzeba.",
                "Switch the controller on and tap.\nIts Wi-Fi runs for 3 minutes after start and stays on while connected."));
    }

    private void startConnect() {
        startConnect(false);
    }

    /**
     * force: the button of the screen. The search by the name alone sometimes hangs, so it goes straight to
     * the list of networks of Android (only the controller's, with the saved password).
     */
    private void startConnect(boolean force) {
        if (busy) return;
        wifiOff = false;
        List<String> need = new ArrayList<>();
        if (Build.VERSION.SDK_INT >= 33) {
            if (checkSelfPermission("android.permission.NEARBY_WIFI_DEVICES") != PackageManager.PERMISSION_GRANTED)
                need.add("android.permission.NEARBY_WIFI_DEVICES");
        } else if (checkSelfPermission(Manifest.permission.ACCESS_FINE_LOCATION) != PackageManager.PERMISSION_GRANTED) {
            need.add(Manifest.permission.ACCESS_FINE_LOCATION);
        }
        // Android 17+: traffic to the controller (a local network address) needs this runtime permission
        if (Build.VERSION.SDK_INT >= 37
                && checkSelfPermission("android.permission.ACCESS_LOCAL_NETWORK") != PackageManager.PERMISSION_GRANTED)
            need.add("android.permission.ACCESS_LOCAL_NETWORK");
        if (!need.isEmpty() && !prefs.getBoolean("asked", false)) {
            prefs.edit().putBoolean("asked", true).apply();
            requestPermissions(need.toArray(new String[0]), PERMISSIONS);
            return;
        }
        connecting();
        String wifi = "?";
        try {
            wifi = ((android.net.wifi.WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE)).isWifiEnabled() ? "on" : "off";
        } catch (RuntimeException ignored) {
        }
        Journal.add("connect" + (force ? " (button)" : " (automatic)") + ", Wi-Fi of the phone: " + wifi
                + ", network of the controller: " + prefs.getString("ssid", "TonexConfig"));
        // a tap on the button while searching starts again: only the newest search may go on
        final int gen = ++connectGen;
        // the phone may still be (or already be) on the network of the controller: then no request is needed
        link.useCurrent(this, found -> {
            if (gen != connectGen) return;
            if (found) return;
            tries = 1;
            forceMode = force;
            searchNetwork();
        });
    }

    /** One request for the network of the controller; a request that is not answered is repeated, as a tap would. */
    private void searchNetwork() {
        String ssid = prefs.getString("ssid", "TonexConfig"), pw = prefs.getString("password", "12345678");
        link.setTimeout(forceMode ? 20000 : 12000);
        if (forceMode) link.choose(ssid, pw, this);
        else link.connect(ssid, pw, this);
    }

    @Override
    public void onSearchFailed(String why) {
        int max = forceMode ? 3 : 4;
        Journal.add("search failed, try " + tries + " of " + max);
        if (!busy && !link.up() && tries < max && connectScreen.getVisibility() == View.VISIBLE) {
            tries++;
            connectInfo.setTextColor(Ui.MUTED);
            connectInfo.setText(Ui.t("Szukam sieci sterownika… próba " + tries + " z " + max,
                    "Looking for the controller… try " + tries + " of " + max));
            final int gen = connectGen;
            main.postDelayed(() -> {
                if (gen == connectGen && !link.up()) searchNetwork();
            }, 400);
            return;
        }
        onLinkDown(why);
    }

    /** The log of the connection (no password in it) goes to the clipboard, to paste in a message. */
    private void copyLog() {
        android.content.ClipboardManager cm = (android.content.ClipboardManager) getSystemService(CLIPBOARD_SERVICE);
        if (cm != null)
            cm.setPrimaryClip(android.content.ClipData.newPlainText("ToneX Stage log", Journal.dump(this)));
        android.widget.Toast.makeText(this, Ui.t("Log skopiowany. Wklej go w wiadomości.", "Log copied. Paste it in a message."),
                android.widget.Toast.LENGTH_LONG).show();
    }

    /** Manual: the list of networks of Android, for a controller with another name or after a failed search. */
    private void chooseNetwork() {
        if (busy) return;
        LinearLayout box = Ui.column(this);
        box.setPadding(Ui.dp(this, 20), Ui.dp(this, 8), Ui.dp(this, 20), 0);
        TextView hint = Ui.text(this, Ui.t(
                "Android pokaże listę sieci w pobliżu: wybierz sieć sterownika. Hasło sieci:",
                "Android shows the networks nearby: pick the network of the controller. Its password:"), 14, Ui.MUTED, false);
        box.addView(hint);
        EditText pass = new EditText(this);
        pass.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
        pass.setText(prefs.getString("password", "12345678"));
        pass.setTextColor(Ui.TEXT);
        box.addView(pass);
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Wybierz sieć", "Choose a network"))
                .setView(box)
                .setPositiveButton(Ui.t("Pokaż sieci", "Show networks"), (d, w) -> {
                    String pw = pass.getText().toString();
                    prefs.edit().putString("password", pw).apply();
                    connecting();
                    ++connectGen;
                    Journal.add("connect (choose network)");
                    tries = 99;          // the list of Android waits for the user: no repeating
                    link.setTimeout(60000);
                    link.choose(pw, this);
                })
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null)
                .show();
    }

    /** Manual: the user joins the network in the Wi-Fi settings of the phone and comes back. */
    private void openWifiSettings() {
        fromWifiSettings = true;
        try {
            startActivity(new Intent(android.provider.Settings.Panel.ACTION_WIFI));
        } catch (Exception e) {
            startActivity(new Intent(android.provider.Settings.ACTION_WIFI_SETTINGS));
        }
    }

    private void connecting() {
        connectScreen.setVisibility(View.VISIBLE);
        connected.setVisibility(View.GONE);
        // stays a button while searching: a tap starts the search again (see startConnect)
        connectButton.setText(Ui.t("POŁĄCZ", "CONNECT"));
        connectButton.setEnabled(true);
        connectButton.setAlpha(0.6f);
        connectInfo.setTextColor(Ui.MUTED);
        connectInfo.setText(Ui.t("Android może zapytać o połączenie z urządzeniem: wybierz Połącz.",
                "Android may ask to connect to the device: choose Connect."));
        setStep(0);
    }

    @Override
    public void onRequestPermissionsResult(int code, String[] permissions, int[] results) {
        if (code == PERMISSIONS)
            startConnect();
    }

    @Override
    public void onLinkUp() {
        setStep(2);
        failures = 0;
        Journal.add("network joined, asking the controller for its state");
        link.state((text, error) -> {
            if (text != null) {
                try {
                    rig = Rig.parse(text);
                } catch (Exception ignored) {
                }
                pendingSlot = -1;
                reconnects = 0;
                reconnectPending = false;
                Journal.add("connected: the controller answers");
                loadCatalog();
                setStep(3);
                connectScreen.setVisibility(View.GONE);
                connected.setVisibility(View.VISIBLE);
                selectTab(tab);
                refresh();
                poll();
            } else {
                onLinkDown(Ui.t("Sieć jest, ale sterownik nie odpowiada: ", "The network is there, but the controller does not answer: ") + error);
            }
        });
    }

    @Override
    public void onLinkDown(String why) {
        Journal.add("link down: " + why);
        if (busy) return;   // an update restarts the controller: expected
        if (wifiOff) {
            wifiIsOff();
            return;
        }
        boolean wasUp = rig != null;
        rig = null;
        catalog = null;
        if (editor != null) editor.close();
        showConnect(why);
        // a connection that was there and is lost: the app joins again by itself, a few times
        if (wasUp && prefs.getBoolean("auto", true) && reconnects < 3) {
            reconnects++;
            Journal.add("automatic reconnect " + reconnects + " of 3" + (resumed ? "" : " (when the app is back)"));
            if (resumed) {
                connectInfo.setTextColor(Ui.MUTED);
                connectInfo.setText(Ui.t("Połączenie utracone. Łączę ponownie…", "Connection lost. Joining again…"));
                main.postDelayed(() -> {
                    if (!link.up() && !busy && resumed) startConnect();
                }, 2500);
            } else {
                reconnectPending = true;
            }
        }
    }

    // ---------------------------------------------------------------- connected

    private void buildConnected() {
        connected = Ui.column(this);
        LinearLayout top = Ui.row(this);
        top.setPadding(Ui.dp(this, 16), Ui.dp(this, 6), Ui.dp(this, 10), Ui.dp(this, 6));
        View dot = new View(this);
        GradientDrawable g = new GradientDrawable();
        g.setShape(GradientDrawable.OVAL);
        g.setColor(Ui.GOOD);
        dot.setBackground(g);
        top.addView(dot, new LinearLayout.LayoutParams(Ui.dp(this, 9), Ui.dp(this, 9)));
        statusLine = Ui.text(this, "", 12, Ui.MUTED, false);
        statusLine.setPadding(Ui.dp(this, 10), 0, 0, 0);
        top.addView(statusLine, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        TextView full = Ui.text(this, Ui.t("TRYB SCENICZNY", "STAGE MODE"), 11, Ui.ACCENT, true);
        full.setPadding(Ui.dp(this, 10), Ui.dp(this, 8), Ui.dp(this, 10), Ui.dp(this, 8));
        full.setOnClickListener(v -> setStageMode(true));
        top.addView(full);
        connected.addView(top);

        content = new FrameLayout(this);
        connected.addView(content, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1));

        stage = new StageView(this, this);
        content.addView(stage);

        // the views in the order of the tabs: Stage, Setlist, Panel, Tools
        ScrollView ss = new ScrollView(this);
        setlistBox = Ui.column(this);
        setlistBox.setPadding(Ui.dp(this, 16), Ui.dp(this, 8), Ui.dp(this, 16), Ui.dp(this, 24));
        ss.addView(setlistBox);
        ss.setVisibility(View.GONE);
        content.addView(ss);

        panel = new WebView(this);
        panel.setBackgroundColor(Ui.BG);
        WebSettings ws = panel.getSettings();
        ws.setJavaScriptEnabled(true);
        ws.setDomStorageEnabled(true);
        ws.setCacheMode(WebSettings.LOAD_NO_CACHE);
        panel.setWebViewClient(new WebViewClient());
        panel.setVisibility(View.GONE);
        content.addView(panel);

        ScrollView ts = new ScrollView(this);
        toolsBox = Ui.column(this);
        toolsBox.setPadding(Ui.dp(this, 16), Ui.dp(this, 8), Ui.dp(this, 16), Ui.dp(this, 24));
        ts.addView(toolsBox);
        ts.setVisibility(View.GONE);
        content.addView(ts);
        buildTools();

        tabs = Ui.row(this);
        tabs.setBackgroundColor(0xFF0D0D0D);
        String[] names = { Ui.t("SCENA", "STAGE"), Ui.t("SETLISTA", "SETLIST"), "PANEL", Ui.t("NARZĘDZIA", "TOOLS") };
        for (int i = 0; i < names.length; i++) {
            final int index = i;
            TextView t = Ui.text(this, names[i], 12, 0xFF8A8A8A, true);
            t.setLetterSpacing(0.08f);
            t.setGravity(Gravity.CENTER);
            t.setOnClickListener(v -> selectTab(index));
            tabs.addView(t, new LinearLayout.LayoutParams(0, Ui.dp(this, 54), 1));
        }
        connected.addView(tabs);
        root.addView(connected);
    }

    private void selectTab(int index) {
        tab = index;
        if (editor != null && index != 0) editor.close();
        for (int i = 0; i < content.getChildCount(); i++)
            content.getChildAt(i).setVisibility(i == index ? View.VISIBLE : View.GONE);
        for (int i = 0; i < tabs.getChildCount(); i++) {
            TextView t = (TextView) tabs.getChildAt(i);
            t.setTextColor(i == index ? Ui.TEXT : 0xFF8A8A8A);
            t.setBackground(i == index ? topLine() : null);
        }
        if (index == 2 && panel.getUrl() == null)
            panel.loadUrl(Link.ADDRESS + "/stage");
        if (index == 1) buildSetlist();
        if (index == 3) refreshTools();
    }

    private android.graphics.drawable.Drawable topLine() {
        GradientDrawable line = new GradientDrawable();
        line.setColor(Ui.ACCENT);
        android.graphics.drawable.LayerDrawable l = new android.graphics.drawable.LayerDrawable(
                new android.graphics.drawable.Drawable[] { line });
        l.setLayerHeight(0, Ui.dp(this, 3));
        l.setLayerGravity(0, Gravity.TOP);
        return l;
    }

    private void setStageMode(boolean on) {
        if (stageMode == on || connected == null) return;
        stageMode = on;
        tabs.setVisibility(on ? View.GONE : View.VISIBLE);
        ((View) statusLine.getParent()).setVisibility(on ? View.GONE : View.VISIBLE);
        if (on) selectTab(0);
        WindowInsetsController w = getWindow().getInsetsController();
        if (w != null) {
            if (on) {
                w.hide(WindowInsets.Type.systemBars());
                w.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            } else {
                w.show(WindowInsets.Type.systemBars());
            }
        }
        applyOptions();
    }

    private final Runnable poller = this::poll;

    private void poll() {
        main.removeCallbacks(poller);
        if (!resumed || !link.up() || busy || wifiOff) return;
        link.state((text, error) -> {
            if (text != null) {
                failures = 0;
                try {
                    rig = accept(Rig.parse(text));
                    refresh();
                } catch (Exception ignored) {
                }
            } else if (++failures >= 6) {
                onLinkDown(Ui.t("Sterownik przestał odpowiadać", "The controller stopped answering"));
                link.disconnect();
                return;
            }
            main.postDelayed(poller, 350);
        });
    }

    /**
     * A new state, made steady: while a preset chosen here is not reported yet, the state (asked for before the
     * choice reached the controller) keeps that preset and no tone values; a moment of zeros in the tone of the
     * same preset (the controller reloading it) keeps the values before.
     */
    private Rig accept(Rig r) {
        Rig old = rig;
        if (pendingSlot >= 0) {
            if (r.slot == pendingSlot || android.os.SystemClock.uptimeMillis() > pendingUntil) {
                pendingSlot = -1;
            } else {
                r.slot = pendingSlot;
                for (int id = Rig.GAIN; id <= Rig.VOLUME; id++) r.known[id] = false;
                if (old != null) { r.blocks.clear(); r.blocks.addAll(old.blocks); }
                return r;
            }
        }
        // effects switched here: the state keeps the switch until the controller reports it
        if (!pendingOn.isEmpty()) {
            long now = android.os.SystemClock.uptimeMillis();
            for (Rig.Block b : r.blocks) {
                Boolean want = pendingOn.get(b.id);
                if (want == null) continue;
                Long until = pendingOnUntil.get(b.id);
                if (b.on == want || until == null || now > until) {
                    // reported (or waited long enough): the state is right from now on
                    pendingOn.remove(b.id);
                    pendingOnUntil.remove(b.id);
                } else {
                    b.on = want;
                }
            }
        }
        if (old != null && old.slot == r.slot) {
            boolean zero = true, before = false;
            for (int id = Rig.GAIN; id <= Rig.TREBLE; id++) {
                if (r.params[id] != 0) zero = false;
                if (old.known[id] && old.params[id] != 0) before = true;
            }
            if (zero && before)
                for (int id = Rig.GAIN; id <= Rig.TREBLE; id++) {
                    r.params[id] = old.params[id];
                    r.known[id] = old.known[id];
                    String t = old.num.get(id);
                    if (t != null) r.num.put(id, t);
                }
        }
        return r;
    }

    private void loadCatalog() {
        loadCatalog(null);
    }

    /** Reads /stage/catalog; then runs after, when given. A 404 (a firmware without it) is remembered. */
    private void loadCatalog(Runnable after) {
        if (catalogLoading) return;
        catalogLoading = true;
        link.get("/stage/catalog", 8000, (text, error) -> {
            catalogLoading = false;
            catalog = null;
            catalogMissing = false;
            if (text != null) {
                try {
                    catalog = Catalog.parse(text);
                } catch (Exception e) {
                    catalog = null;
                }
            } else if (error != null && (error.contains("404") || error.toLowerCase(Locale.ROOT).contains("not found"))) {
                catalogMissing = true;
            }
            if (after != null) after.run();
        });
    }

    private void refresh() {
        stage.show(rig);
        if (editor != null) editor.update(rig);
        String status = Ui.t("Połączono ze sterownikiem · internet z danych komórkowych",
                "Connected to the controller · internet over mobile data");
        // the ToneX Pedal keeps nothing by itself; the One and the One+ save what is changed
        if (rig != null && rig.banks)
            status += "\n" + Ui.t("Zapis na pedale: MODEL + PRESET.", "Save on the pedal: MODEL + PRESET.");
        statusLine.setText(status);
        if (tab == 1) updateSetlistHeader();
        if (versionLine != null && rig != null)
            versionLine.setText(Ui.t("Firmware sterownika: ", "Controller firmware: ") + rig.version);
    }

    // ---------------------------------------------------------------- the Stage

    @Override
    public void step(int direction) {
        if (rig == null || !rig.ready) return;
        select(rig.step(direction));
    }

    private void select(int preset) {
        link.command("s " + preset);
        pendingOn.clear();
        pendingOnUntil.clear();
        pendingSlot = preset;
        pendingUntil = android.os.SystemClock.uptimeMillis() + 2500;
        if (rig != null) {
            rig.slot = preset;
            for (int id = Rig.GAIN; id <= Rig.VOLUME; id++) rig.known[id] = false;
            stage.show(rig);
        }
    }

    /** "o" before or after the amp, "y" the sync with the tempo, "v" the note (firmware 1.1.7) */
    @Override
    public void blockSet(char command, int block, int value) {
        link.command(command + " " + block + " " + value);
    }

    @Override
    public void toggle(Rig.Block block) {
        pendingOn.put(block.id, block.on);
        pendingOnUntil.put(block.id, android.os.SystemClock.uptimeMillis() + 2500);
        link.command("b " + block.id + " " + (block.on ? 1 : 0));
    }

    @Override
    public void param(int id, int value) {
        link.command("p " + id + " " + value);
    }

    /** A tap on a tone bar of the Stage: a big slider with minus and plus, for setting the value exactly. */
    @Override
    public void adjust(int id, String label, int raw) {
        // with firmware 1.1.7 the knobs are 0.0-10.0 (the bar counts tenths, - and + move 0.1); before it 0-100
        final boolean tenths = rig != null && rig.knobsInTenths() && Rig.isKnob(id);
        final int[] pct = { Math.max(0, Math.min(100, Math.round(raw * 100 / 127f))) };
        if (tenths && rig.num.get(id) != null) {
            try {
                // the number of the pedal itself, when it agrees with the value (within a tenth)
                int t = (int) Math.round(Double.parseDouble(rig.num.get(id).trim()) * 10);
                if (Math.abs(t - pct[0]) <= 1) pct[0] = Math.max(0, Math.min(100, t));
            } catch (NumberFormatException ignored) {
            }
        }
        final long[] last = { 0 };
        final boolean[] dirty = { false };
        LinearLayout box = Ui.column(this);
        box.setGravity(Gravity.CENTER_HORIZONTAL);
        box.setPadding(Ui.dp(this, 20), Ui.dp(this, 8), Ui.dp(this, 20), 0);
        TextView big = Ui.text(this, tenths ? Rig.tenths(pct[0]) : String.valueOf(pct[0]), 72, Ui.ACCENT, true);
        big.setGravity(Gravity.CENTER);
        box.addView(big);
        SeekBar bar = new SeekBar(this);
        bar.setMax(100);
        bar.setProgress(pct[0]);
        bar.setPadding(Ui.dp(this, 18), Ui.dp(this, 22), Ui.dp(this, 18), Ui.dp(this, 22));
        GradientDrawable thumb = new GradientDrawable();
        thumb.setShape(GradientDrawable.OVAL);
        thumb.setColor(Ui.ACCENT);
        thumb.setSize(Ui.dp(this, 34), Ui.dp(this, 34));
        bar.setThumb(thumb);
        bar.setThumbOffset(0);
        bar.setProgressTintList(ColorStateList.valueOf(Ui.ACCENT));
        bar.setProgressBackgroundTintList(ColorStateList.valueOf(0xFF3A3530));
        box.addView(bar, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT));

        // sends the value now, or (when one went a moment ago) a little later: only the last one counts
        final Runnable send = new Runnable() {
            @Override
            public void run() {
                dirty[0] = false;
                last[0] = android.os.SystemClock.uptimeMillis();
                param(id, Math.round(pct[0] * 127 / 100f));
            }
        };
        final Runnable change = () -> {
            big.setText(tenths ? Rig.tenths(pct[0]) : String.valueOf(pct[0]));
            if (bar.getProgress() != pct[0]) bar.setProgress(pct[0]);
            stage.hold(id, Math.round(pct[0] * 127 / 100f));
            main.removeCallbacks(send);
            dirty[0] = true;
            long wait = last[0] + 70 - android.os.SystemClock.uptimeMillis();
            if (wait <= 0) send.run();
            else main.postDelayed(send, wait);
        };
        bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar s, int p, boolean fromUser) {
                if (!fromUser) return;
                pct[0] = p;
                change.run();
            }

            @Override
            public void onStartTrackingTouch(SeekBar s) {
            }

            @Override
            public void onStopTrackingTouch(SeekBar s) {
            }
        });

        LinearLayout row = Ui.row(this);
        row.addView(stepButton("−", -1, pct, change), new LinearLayout.LayoutParams(0, Ui.dp(this, 76), 1));
        View gap = new View(this);
        row.addView(gap, new LinearLayout.LayoutParams(Ui.dp(this, 14), 1));
        row.addView(stepButton("+", 1, pct, change), new LinearLayout.LayoutParams(0, Ui.dp(this, 76), 1));
        box.addView(row, Ui.wide(this, 6));
        String holdHint = tenths ? Ui.t("Krok 0,1. Przytrzymaj − lub +, żeby zmieniać szybciej.", "Step 0.1. Hold − or + to change faster.")
                : Ui.t("Przytrzymaj − lub +, żeby zmieniać szybciej.", "Hold − or + to change faster.");
        if (rig != null && rig.banks)
            holdHint += "\n" + Ui.t("Zapis na pedale: MODEL + PRESET.", "Save on the pedal: MODEL + PRESET.");
        TextView hint = Ui.text(this, holdHint, 12, Ui.MUTED, false);
        hint.setGravity(Gravity.CENTER);
        box.addView(hint, Ui.wide(this, 10));

        AlertDialog dialog = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(label)
                .setView(box)
                .setPositiveButton(Ui.t("Gotowe", "Done"), null)
                .create();
        dialog.setOnDismissListener(d -> {
            main.removeCallbacks(send);
            if (dirty[0]) send.run();       // the last value always goes to the controller
        });
        dialog.show();
    }

    /** The big minus or plus: one step for a tap, repeating while it is held. */
    private View stepButton(String sign, int dir, int[] pct, Runnable change) {
        TextView b = Ui.text(this, sign, 34, 0xFF111111, true);
        b.setGravity(Gravity.CENTER);
        Ui.pressable(b, Ui.round(Ui.ACCENT, 0, 16, this));
        final Runnable repeat = new Runnable() {
            @Override
            public void run() {
                int v = Math.max(0, Math.min(100, pct[0] + dir));
                if (v != pct[0]) {
                    pct[0] = v;
                    change.run();
                }
                main.postDelayed(this, 80);
            }
        };
        b.setOnTouchListener((v, e) -> {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    v.setPressed(true);
                    int first = Math.max(0, Math.min(100, pct[0] + dir));
                    if (first != pct[0]) {
                        pct[0] = first;
                        change.run();
                    }
                    main.postDelayed(repeat, 420);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    v.setPressed(false);
                    main.removeCallbacks(repeat);
                    return true;
                default:
                    return true;
            }
        });
        return b;
    }

    @Override
    public void edit(Rig.Block block) {
        if (rig == null || !rig.ready) return;
        boolean isAmp = block == null || block.category == 32;
        if (isAmp && block == null)
            for (Rig.Block b : rig.blocks) if (b.category == 32) block = b;
        Catalog.Kind kind = null;
        if (catalog != null)
            kind = block != null ? catalog.kind(block) : catalog.kind("Amp");
        String why;
        if (catalog != null)
            why = Ui.t("Katalog sterownika nie ma ustawień tego efektu.", "The catalog of the controller has no settings for this effect.");
        else if (catalogMissing)
            why = Ui.t("To firmware sterownika nie podaje ustawień efektów. Potrzebna jest wersja 1.1.1 lub nowsza.",
                    "The firmware of the controller does not give the settings of effects. Version 1.1.1 or newer is needed.");
        else
            why = Ui.t("Wczytuję ustawienia efektów ze sterownika…", "Reading the settings of effects from the controller…");
        if (kind == null && isAmp)
            kind = Catalog.defaultAmp();
        editor.show(rig, block, kind, isAmp, why);
        // not read yet (or it failed): ask again, and show the block once it is there
        if (catalog == null && !catalogMissing) {
            final Rig.Block asked = block;
            loadCatalog(() -> {
                if (!editor.open() || editor.block() != asked) return;
                if (catalog != null || catalogMissing) edit(asked);
                else editor.note(Ui.t("Nie udało się wczytać ustawień ze sterownika. Zamknij i przytrzymaj kafelek ponownie.",
                        "The settings could not be read from the controller. Close and hold the tile again."));
            });
        }
    }

    @Override
    public void closed() {
    }

    @Override
    public void ampPicture() {
        if (rig == null) return;
        String[] items = new String[AMPS.length + 1];
        System.arraycopy(AMPS, 0, items, 0, AMPS.length);
        items[AMPS.length] = Ui.t("Bez obrazka", "No picture");
        final int slot = rig.slot;
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Wzmacniacz presetu ", "Amp of preset ") + rig.label(slot))
                .setItems(items, (dlg, which) -> link.command("g " + slot + " " + (which < AMPS.length ? which : 255)))
                .show();
    }

    // ---------------------------------------------------------------- the setlist

    private List<Integer> setlist() {
        List<Integer> l = new ArrayList<>();
        try {
            JSONArray a = new JSONArray(prefs.getString("setlist", "[]"));
            for (int i = 0; i < a.length(); i++) l.add(a.getInt(i));
        } catch (Exception ignored) {
        }
        return l;
    }

    private void saveSetlist(List<Integer> l) {
        prefs.edit().putString("setlist", new JSONArray(l).toString()).apply();
    }

    private TextView setNow, setNext;

    private void buildSetlist() {
        setlistBox.removeAllViews();
        List<Integer> l = setlist();
        int at = Math.min(prefs.getInt("setpos", 0), Math.max(0, l.size() - 1));
        setlistBox.addView(Ui.label(this, Ui.t("Setlista", "Setlist")), Ui.wide(this, 8));

        LinearLayout now = Ui.card(this);
        setNow = Ui.text(this, "", 24, Ui.TEXT, true);
        setNext = Ui.text(this, "", 13, Ui.MUTED, false);
        setNext.setPadding(0, Ui.dp(this, 6), 0, 0);
        now.addView(setNow);
        now.addView(setNext);
        LinearLayout buttons = Ui.row(this);
        LinearLayout.LayoutParams half = new LinearLayout.LayoutParams(0, Ui.dp(this, 64), 1);
        half.setMargins(0, Ui.dp(this, 14), Ui.dp(this, 5), 0);
        buttons.addView(Ui.button(this, "◀  " + Ui.t("Poprzedni", "Previous"), false, v -> song(-1)), half);
        LinearLayout.LayoutParams half2 = new LinearLayout.LayoutParams(0, Ui.dp(this, 64), 1);
        half2.setMargins(Ui.dp(this, 5), Ui.dp(this, 14), 0, 0);
        buttons.addView(Ui.button(this, Ui.t("Następny", "Next") + "  ▶", true, v -> song(1)), half2);
        now.addView(buttons);
        setlistBox.addView(now, Ui.wide(this, 10));
        updateSetlistHeader();

        for (int i = 0; i < l.size(); i++) {
            final int index = i;
            LinearLayout r = Ui.row(this);
            r.setPadding(Ui.dp(this, 14), 0, Ui.dp(this, 4), 0);
            Ui.pressable(r, Ui.round(i == at ? 0xFF2A1A12 : Ui.PANEL, i == at ? Ui.ACCENT : Ui.LINE, 10, this));
            r.setOnClickListener(v -> { prefs.edit().putInt("setpos", index).apply(); select(l.get(index)); buildSetlist(); });
            TextView n = Ui.text(this, (i + 1) + ".", 14, Ui.MUTED, true);
            r.addView(n, new LinearLayout.LayoutParams(Ui.dp(this, 30), ViewGroup.LayoutParams.WRAP_CONTENT));
            TextView p = Ui.text(this, (rig != null ? rig.label(l.get(i)) : Rig.slotLabel(false, l.get(i))) + "  ", 15, Ui.ACCENT, true);
            r.addView(p);
            TextView name = Ui.text(this, rig != null ? rig.presetName(l.get(i)) : "", 15, Ui.TEXT, true);
            r.addView(name, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
            TextView up = Ui.text(this, "↑", 20, Ui.MUTED, true);
            up.setPadding(Ui.dp(this, 12), Ui.dp(this, 12), Ui.dp(this, 12), Ui.dp(this, 12));
            up.setOnClickListener(v -> { if (index > 0) { l.add(index - 1, l.remove(index)); saveSetlist(l); buildSetlist(); } });
            r.addView(up);
            TextView x = Ui.text(this, "×", 22, Ui.MUTED, true);
            x.setPadding(Ui.dp(this, 12), Ui.dp(this, 10), Ui.dp(this, 12), Ui.dp(this, 10));
            x.setOnClickListener(v -> { l.remove(index); saveSetlist(l); buildSetlist(); });
            r.addView(x);
            LinearLayout.LayoutParams lp = Ui.wide(this, 8);
            lp.height = Ui.dp(this, 54);
            setlistBox.addView(r, lp);
        }
        LinearLayout actions = Ui.row(this);
        LinearLayout.LayoutParams a1 = new LinearLayout.LayoutParams(0, Ui.dp(this, 52), 1);
        a1.setMargins(0, 0, Ui.dp(this, 5), 0);
        actions.addView(Ui.button(this, "+ " + Ui.t("Dodaj preset", "Add preset"), true, v -> addToSetlist()), a1);
        LinearLayout.LayoutParams a2 = new LinearLayout.LayoutParams(0, Ui.dp(this, 52), 1);
        a2.setMargins(Ui.dp(this, 5), 0, 0, 0);
        actions.addView(Ui.button(this, Ui.t("Wyczyść", "Clear"), false, v -> new AlertDialog.Builder(this,
                android.R.style.Theme_DeviceDefault_Dialog_Alert).setMessage(Ui.t("Wyczyścić setlistę?", "Clear the setlist?"))
                .setPositiveButton(Ui.t("Wyczyść", "Clear"), (d, w) -> { saveSetlist(new ArrayList<>()); buildSetlist(); })
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show()), a2);
        setlistBox.addView(actions, Ui.wide(this, 16));
        TextView hint = Ui.text(this, Ui.t("Ułóż kolejność presetów na koncert. Stuknięcie w utwór od razu go wybiera, a przyciski przechodzą do poprzedniego i następnego.",
                "Put the presets in the order of the gig. A tap on a song selects it, the buttons go to the previous and the next one."), 13, Ui.MUTED, false);
        hint.setLineSpacing(0, 1.3f);
        setlistBox.addView(hint, Ui.wide(this, 14));
    }

    private void updateSetlistHeader() {
        if (setNow == null) return;
        List<Integer> l = setlist();
        if (l.isEmpty()) {
            setNow.setText(Ui.t("Pusta setlista", "Empty setlist"));
            setNext.setText(Ui.t("Dodaj presety poniżej", "Add presets below"));
            return;
        }
        int at = Math.min(prefs.getInt("setpos", 0), l.size() - 1);
        String name = rig != null ? rig.presetName(l.get(at)) : "";
        setNow.setText(String.format(Locale.ROOT, "%d / %d   %s", at + 1, l.size(), name));
        setNext.setText(at + 1 < l.size() ? Ui.t("Następny: ", "Next: ") + (rig != null ? rig.presetName(l.get(at + 1)) : "")
                : Ui.t("To ostatni utwór", "This is the last song"));
    }

    private void song(int direction) {
        List<Integer> l = setlist();
        if (l.isEmpty()) return;
        int at = Math.max(0, Math.min(l.size() - 1, Math.min(prefs.getInt("setpos", 0), l.size() - 1) + direction));
        prefs.edit().putInt("setpos", at).apply();
        select(l.get(at));
        buildSetlist();
    }

    private void addToSetlist() {
        if (rig == null) return;
        List<String> names = new ArrayList<>();
        List<Integer> slots = new ArrayList<>();
        int open = 0;
        for (int i = 0; i < rig.presets.size(); i++) {
            if (!rig.presets.get(i).on) continue;
            // the list opens at the preset that plays now (or the first one after it)
            if (i <= rig.slot) open = names.size();
            names.add(String.format(Locale.ROOT, "%s  %s", rig.label(i), rig.presetName(i)));
            slots.add(i);
        }
        final int first = open;
        AlertDialog dialog = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Dodaj do setlisty", "Add to the setlist"))
                .setItems(names.toArray(new String[0]), (d, which) -> {
                    List<Integer> l = setlist();
                    l.add(slots.get(which));
                    saveSetlist(l);
                    buildSetlist();
                }).create();
        dialog.show();
        // up to 150 presets: a list that scrolls with a fast handle, opened at the preset that plays
        android.widget.ListView list = dialog.getListView();
        list.setFastScrollEnabled(names.size() > 30);
        if (names.size() > 20) list.setSelectionFromTop(first, Ui.dp(this, 80));
    }


    // ---------------------------------------------------------------- updates from GitHub

    private interface Job {
        void run(Network internet) throws Exception;
    }

    private LinearLayout updBox;
    private ProgressBar getBar;
    // the last message of the updates card (an error, or what happened), and whether a fetch runs
    private String updNote;
    private boolean updNoteBad, fetching;

    private final BroadcastReceiver installResult = new BroadcastReceiver() {
        @Override
        @SuppressWarnings("deprecation")
        public void onReceive(Context c, Intent i) {
            int status = i.getIntExtra(PackageInstaller.EXTRA_STATUS, -1);
            if (status == PackageInstaller.STATUS_PENDING_USER_ACTION) {
                Intent confirm = i.getParcelableExtra(Intent.EXTRA_INTENT);
                if (confirm != null) startActivity(confirm);
            } else if (status != PackageInstaller.STATUS_SUCCESS && status != PackageInstaller.STATUS_FAILURE_ABORTED) {
                String m = i.getStringExtra(PackageInstaller.EXTRA_STATUS_MESSAGE);
                alert(Ui.t("Nie udało się zainstalować", "The installation failed"), m == null ? "" : m);
            }
        }
    };

    private List<Updater.Release> releases() {
        String json = prefs.getString("releases", null);
        if (json == null) return null;
        try {
            return Updater.parse(json);
        } catch (Exception e) {
            return null;
        }
    }

    private String appVersionName() {
        try {
            return getPackageManager().getPackageInfo(getPackageName(), 0).versionName;
        } catch (Exception e) {
            return "";
        }
    }

    private void updateRow(String head, String body, String button, boolean primary, View.OnClickListener click) {
        updBox.addView(Ui.text(this, head, 14, Ui.TEXT, true), Ui.wide(this, updBox.getChildCount() == 0 ? 0 : 14));
        if (body != null && !body.isEmpty()) {
            TextView t = Ui.text(this, body, 13, Ui.MUTED, false);
            t.setLineSpacing(0, 1.3f);
            updBox.addView(t, Ui.wide(this, 4));
        }
        if (button != null) updBox.addView(Ui.button(this, button, primary, click), Ui.wide(this, 10));
    }

    /** The first lines of the notes of a release, without the markdown marks */
    private static String shortNotes(String notes) {
        String n = notes == null ? "" : notes.replaceAll("[#*`>]", "").replaceAll("\\r", "").trim();
        if (n.length() > 280) n = n.substring(0, 280).replaceAll("\\s+\\S*$", "") + "…";
        return n;
    }

    private void renderUpdates() {
        if (updBox == null) return;
        updBox.removeAllViews();
        List<Updater.Release> list = releases();
        boolean available = false;

        if (list == null) {
            updateRow(Ui.t("Nie sprawdzano jeszcze", "Not checked yet"),
                    Ui.t("Aplikacja zagląda na GitHub po nowe wydania firmware i aplikacji. Sprawdza raz na dobę, gdy telefon ma internet.",
                            "The app looks on GitHub for new releases of the firmware and of itself. It checks once a day when the phone has internet."),
                    null, false, null);
        } else {
            // the firmware of the controller
            String running = rig != null ? rig.version : "";
            int[] rv = versionOf(running);
            String board = running.lastIndexOf('-') > 0 ? running.substring(0, running.lastIndexOf('-')) : "";
            if (rv != null && !board.isEmpty()) {
                Updater.Release r = Updater.newest(list, board + "-v");
                if (r != null && Updater.compare(r.ver, rv) > 0) {
                    available = true;
                    Updater.Asset bin = r.ending("-update-0x10000.bin");
                    File have = bin != null ? Updater.cached(this, bin) : null;
                    String head = Ui.t("Firmware ", "Firmware ") + Updater.text(r.ver) + Ui.t(" (masz ", " (you have ") + Updater.text(rv) + ")";
                    if (bin == null) {
                        updateRow(head, shortNotes(r.notes) + "\n\n" + Ui.t("Dla tej płytki wydanie nie ma pliku do wgrania z aplikacji. Pobierz go na komputer i wgraj przez USB.",
                                "The release has no file for this board to install from the app. Download it on a computer and flash it over USB."),
                                Ui.t("Otwórz stronę wydania", "Open the release page"), false, v -> openPage(r.page));
                    } else if (have != null) {
                        updateRow(head, shortNotes(r.notes) + "\n\n" + Ui.t("Plik jest pobrany i sprawdzony.", "The file is fetched and checked."),
                                Ui.t("Wgraj do sterownika", "Install on the controller"), true, v -> {
                                    try {
                                        checkFirmware(readFile(have));
                                    } catch (Exception e) {
                                        alert(Ui.t("Błąd pliku", "File error"), e.getMessage());
                                    }
                                });
                    } else {
                        updateRow(head, shortNotes(r.notes),
                                Ui.t("Pobierz", "Download") + " (" + (bin.size / 1024) + " KB)", true, v -> getFile(r, bin, false));
                    }
                } else {
                    updateRow(Ui.t("Firmware jest aktualny", "The firmware is up to date"), running, null, false, null);
                }
            }
            // this app
            int[] av = versionOf(appVersionName());
            Updater.Release a = Updater.newest(list, "app-v");
            if (av != null && a != null && Updater.compare(a.ver, av) > 0) {
                available = true;
                Updater.Asset apk = a.ending(".apk");
                String head = Ui.t("Aplikacja ", "App ") + Updater.text(a.ver) + Ui.t(" (masz ", " (you have ") + Updater.text(av) + ")";
                if (apk == null) {
                    updateRow(head, shortNotes(a.notes), Ui.t("Otwórz stronę wydania", "Open the release page"), false, v -> openPage(a.page));
                } else {
                    File have = Updater.cached(this, apk);
                    updateRow(head, shortNotes(a.notes) + (have != null ? "\n\n" + Ui.t("Plik jest pobrany i sprawdzony.", "The file is fetched and checked.") : ""),
                            have != null ? Ui.t("Zainstaluj", "Install") : Ui.t("Pobierz i zainstaluj", "Download and install") + " (" + (apk.size / 1024) + " KB)",
                            true, v -> {
                                if (have != null) installApk(have);
                                else getFile(a, apk, true);
                            });
                }
            } else if (av != null && a != null) {
                updateRow(Ui.t("Aplikacja jest aktualna", "The app is up to date"), "ToneX Stage " + appVersionName(), null, false, null);
            }
        }

        if (updNote != null)
            updBox.addView(Ui.text(this, updNote, 13, updNoteBad ? Ui.BAD : Ui.MUTED, false), Ui.wide(this, 12));
        long at = prefs.getLong("checked", 0);
        String when = at == 0 ? "" : Ui.t("Sprawdzono ", "Checked ") + android.text.format.DateFormat.format("d.MM HH:mm", at) + ". ";
        if (!fetching)
            updateRow(when.isEmpty() ? Ui.t("Sprawdź teraz", "Check now") : when.trim(), null,
                    Ui.t("Sprawdź nowe wersje", "Check for updates"), false, v -> checkNow());
        else
            updBox.addView(Ui.text(this, Ui.t("Pracuję…", "Working…"), 13, Ui.MUTED, false), Ui.wide(this, 12));

        if (tabs != null && tabs.getChildCount() > 3) {
            ((TextView) tabs.getChildAt(3)).setText(Ui.t("NARZĘDZIA", "TOOLS") + (available ? " •" : ""));
        }
    }

    /** The result of a check made on the connect screen, where the board of the controller is not known yet */
    private void showUpdatesDialog() {
        List<Updater.Release> list = releases();
        if (list == null) return;
        StringBuilder msg = new StringBuilder();
        int[] av = versionOf(appVersionName());
        Updater.Release a = Updater.newest(list, "app-v");
        Updater.Asset apk = a != null ? a.ending(".apk") : null;
        boolean appNew = av != null && a != null && Updater.compare(a.ver, av) > 0;
        msg.append(Ui.t("Aplikacja: ", "App: ")).append(appNew ? Ui.t("jest ", "there is ") + Updater.text(a.ver) + " (" + Ui.t("masz ", "you have ") + Updater.text(av) + ")"
                : Ui.t("aktualna", "up to date")).append("\n");
        Updater.Release w = Updater.newest(list, "tonex-ws43b-v"), n = Updater.newest(list, "tonex-ws169l-v");
        if (w != null) msg.append("Firmware 4.3B: ").append(Updater.text(w.ver)).append("\n");
        if (n != null) msg.append("Firmware 1,69″: ").append(Updater.text(n.ver)).append("\n");
        msg.append("\n").append(Ui.t("Czy firmware sterownika jest nowszy, aplikacja pokaże po połączeniu w Narzędziach.",
                "Whether the controller needs the new firmware, the app shows once connected, in Tools."));
        AlertDialog.Builder b = new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Aktualizacje", "Updates")).setMessage(msg.toString())
                .setNegativeButton(Ui.t("Zamknij", "Close"), null);
        if (appNew && apk != null) {
            File have = Updater.cached(this, apk);
            b.setPositiveButton(have != null ? Ui.t("Zainstaluj aplikację", "Install the app") : Ui.t("Pobierz i zainstaluj", "Download and install"),
                    (d, x) -> { if (have != null) installApk(have); else getFile(a, apk, true); });
        }
        Updater.Asset bin = w != null ? w.ending("-update-0x10000.bin") : null;
        if (bin != null && Updater.cached(this, bin) == null) {
            b.setNeutralButton(Ui.t("Pobierz firmware 4.3B", "Fetch firmware 4.3B"), (d, x) -> getFile(w, bin, false));
        }
        b.show();
    }

    private void openPage(String url) {
        try {
            startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url)));
        } catch (RuntimeException e) {
            toast(url);
        }
    }

    private byte[] readFile(File f) throws Exception {
        try (InputStream in = new java.io.FileInputStream(f)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] b = new byte[16384];
            for (int n; (n = in.read(b)) > 0; ) out.write(b, 0, n);
            return out.toByteArray();
        }
    }

    /** Once a day, when the phone has internet without leaving the controller (mobile data or another network) */
    private void autoCheck() {
        if (fetching || System.currentTimeMillis() - prefs.getLong("checked", 0) < 24L * 3600 * 1000) return;
        Network n = Updater.internet(this);
        if (n != null) runJob(n, this::checkJob, null, false);
    }

    private void checkJob(Network n) throws Exception {
        String json = Updater.fetchText(n, Updater.API);
        Updater.parse(json);   // refuses a text that is no list of releases
        prefs.edit().putString("releases", json).putLong("checked", System.currentTimeMillis()).apply();
    }

    private void checkNow() {
        updNote = null;
        withInternet(this::checkJob, null);
    }

    private void getFile(Updater.Release r, Updater.Asset a, boolean apk) {
        updNote = null;
        withInternet(n -> {
            File f = Updater.download(this, n, r, a, (done, total) -> main.post(() -> {
                getBar.setVisibility(View.VISIBLE);
                getBar.setProgress((int) (done * 1000 / Math.max(1, total)));
            }));
            main.post(() -> {
                getBar.setVisibility(View.GONE);
                updNote = apk ? null : Ui.t("Pobrane i sprawdzone. Stuknij „Wgraj do sterownika”.", "Fetched and checked. Tap \"Install on the controller\".");
                updNoteBad = false;
                if (apk) installApk(f);
                else toast(Ui.t("Firmware pobrany. Wgrasz go w Narzędziach po połączeniu.", "Firmware fetched. Install it in Tools once connected."));
            });
        }, null);
    }

    private void installApk(File f) {
        if (!getPackageManager().canRequestPackageInstalls()) {
            new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                    .setTitle(Ui.t("Zezwól na instalację", "Allow installing"))
                    .setMessage(Ui.t("Android prosi o jednorazową zgodę, żeby ToneX Stage mogła zainstalować własną nową wersję. Włącz ją i wróć.",
                            "Android asks for a one-time permission so that ToneX Stage can install its own new version. Turn it on and come back."))
                    .setPositiveButton(Ui.t("Ustawienia", "Settings"), (d, w) -> startActivity(
                            new Intent(android.provider.Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName()))))
                    .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show();
            return;
        }
        try {
            Updater.install(this, f);
        } catch (Exception e) {
            alert(Ui.t("Nie udało się zainstalować", "The installation failed"), e.getMessage());
        }
    }

    /** Runs the job over a network with internet. The Wi-Fi of the controller has none: then the app offers to let it go. */
    private void withInternet(Job job, Runnable ok) {
        if (fetching) return;
        Network n = Updater.internet(this);
        if (n != null) {
            runJob(n, job, ok, false);
            return;
        }
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Brak internetu", "No internet"))
                .setMessage(Ui.t("Sieć sterownika nie ma internetu, a dane komórkowe są wyłączone. Rozłączyć sterownik na czas pobierania? Telefon wróci do domowego Wi-Fi, a potem sam połączy się ze sterownikiem.",
                        "The network of the controller has no internet and mobile data is off. Let the controller go while fetching? The phone returns to the Wi-Fi at home and then joins the controller again."))
                .setPositiveButton(Ui.t("Rozłącz i pobierz", "Let go and fetch"), (d, w) -> {
                    fetching = true;
                    main.removeCallbacks(poller);
                    link.disconnect();
                    rig = null;
                    catalog = null;
                    if (editor != null) editor.close();
                    wifiOff = true;   // the controller going is no error now
                    showConnect(Ui.t("Pobieram przez Wi-Fi telefonu…\nPo pobraniu połączę się ze sterownikiem.",
                            "Fetching over the Wi-Fi of the phone…\nI join the controller afterwards."), false);
                    waitInternet(0, job, ok);
                })
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show();
    }

    private void waitInternet(int tries, Job job, Runnable ok) {
        Network n = Updater.internet(this);
        if (n != null) {
            fetching = false;
            runJob(n, job, ok, true);
        } else if (tries > 40) {
            fetching = false;
            wifiOff = false;
            updNote = Ui.t("Telefon nie ma internetu. Włącz domowe Wi-Fi albo dane komórkowe i spróbuj jeszcze raz.",
                    "The phone has no internet. Turn on the Wi-Fi at home or mobile data and try again.");
            updNoteBad = true;
            startConnect();
        } else {
            main.postDelayed(() -> waitInternet(tries + 1, job, ok), 500);
        }
    }

    private void runJob(Network n, Job job, Runnable ok, boolean leftController) {
        fetching = true;
        renderUpdates();
        new Thread(() -> {
            String err = null;
            try {
                job.run(n);
            } catch (Exception e) {
                err = e.getMessage() != null ? e.getMessage() : e.toString();
            }
            final String error = err;
            main.post(() -> {
                fetching = false;
                if (leftController) {
                    wifiOff = false;
                    startConnect();
                }
                getBar.setVisibility(View.GONE);
                if (error != null) {
                    updNote = Ui.t("Nie udało się: ", "Failed: ") + error;
                    updNoteBad = true;
                } else if (ok != null) {
                    ok.run();
                }
                renderUpdates();
            });
        }).start();
    }

    // ---------------------------------------------------------------- the tools

    private ProgressBar updateBar;
    private TextView updateText;

    private void buildTools() {
        toolsBox.addView(Ui.label(this, Ui.t("Aktualizacje", "Updates")), Ui.wide(this, 8));
        LinearLayout uc = Ui.card(this);
        updBox = Ui.column(this);
        uc.addView(updBox);
        getBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        getBar.setMax(1000);
        getBar.setProgressTintList(ColorStateList.valueOf(Ui.ACCENT));
        getBar.setProgressBackgroundTintList(ColorStateList.valueOf(0xFF2A2622));
        getBar.setVisibility(View.GONE);
        uc.addView(getBar, Ui.wide(this, 10));
        toolsBox.addView(uc, Ui.wide(this, 10));
        renderUpdates();

        toolsBox.addView(Ui.label(this, Ui.t("Kopia ustawień", "Settings backup")), Ui.wide(this, 22));
        LinearLayout b = Ui.card(this);
        TextView bt = Ui.text(this, Ui.t("Wi-Fi, MIDI, przyciski i Chocolate, obrazki wzmacniaczy, język. Plik zostaje w telefonie.",
                "Wi-Fi, MIDI, buttons and Chocolate, amp pictures, language. The file stays on the phone."), 13, Ui.MUTED, false);
        bt.setLineSpacing(0, 1.3f);
        b.addView(bt);
        b.addView(Ui.button(this, Ui.t("Zapisz kopię", "Save a backup"), true, v -> saveBackup()), Ui.wide(this, 12));
        b.addView(Ui.button(this, Ui.t("Przywróć z pliku", "Restore from a file"), false, v -> pick(OPEN_BACKUP, "*/*")), Ui.wide(this, 8));
        toolsBox.addView(b, Ui.wide(this, 10));

        toolsBox.addView(Ui.label(this, Ui.t("Aktualizacja firmware", "Firmware update")), Ui.wide(this, 22));
        LinearLayout u = Ui.card(this);
        versionLine = Ui.text(this, "", 14, Ui.TEXT, true);
        u.addView(versionLine);
        updateText = Ui.text(this, Ui.t("Wybierz plik „…-update-0x10000.bin” z wydania. Sterownik zapisze go obok obecnego firmware, sprawdzi i uruchomi ponownie.",
                "Choose the \"…-update-0x10000.bin\" file of a release. The controller writes it next to the current firmware, checks it and restarts."), 13, Ui.MUTED, false);
        updateText.setLineSpacing(0, 1.3f);
        u.addView(updateText, Ui.wide(this, 8));
        updateBar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal);
        updateBar.setMax(1000);
        updateBar.setProgressTintList(ColorStateList.valueOf(Ui.ACCENT));
        updateBar.setProgressBackgroundTintList(ColorStateList.valueOf(0xFF2A2622));
        updateBar.setVisibility(View.GONE);
        u.addView(updateBar, Ui.wide(this, 10));
        u.addView(Ui.button(this, Ui.t("Wybierz plik firmware", "Choose a firmware file"), true, v -> pick(PICK_FIRMWARE, "*/*")),
                Ui.wide(this, 12));
        toolsBox.addView(u, Ui.wide(this, 10));

        toolsBox.addView(Ui.label(this, Ui.t("Wi-Fi sterownika", "Controller Wi-Fi")), Ui.wide(this, 22));
        LinearLayout w = Ui.card(this);
        TextView wt = Ui.text(this, Ui.t(
                "Wyłącza sieć sterownika, np. przed graniem, żeby nie przeszkadzała Bluetooth. Włączysz ją przełącznikiem Wi-Fi na stronie Pedał (4.3B) albo przytrzymując oba przyciski nożne przez 3 s.",
                "Switches the network of the controller off, e.g. before playing, so it does not disturb Bluetooth. Switch it on with the Wi-Fi switch on the Pedal page (4.3B) or by holding both footswitches for 3 s."),
                13, Ui.MUTED, false);
        wt.setLineSpacing(0, 1.3f);
        w.addView(wt);
        w.addView(Ui.button(this, Ui.t("Wyłącz Wi-Fi sterownika", "Switch the controller Wi-Fi off"), false, v -> confirmWifiOff()),
                Ui.wide(this, 12));
        toolsBox.addView(w, Ui.wide(this, 10));

        toolsBox.addView(Ui.label(this, Ui.t("Ustawienia aplikacji", "App settings")), Ui.wide(this, 22));
        LinearLayout s = Ui.card(this);
        s.addView(option(Ui.t("Łącz automatycznie po otwarciu", "Connect when opened"), "auto", true));
        s.addView(option(Ui.t("Ekran nie gaśnie", "Keep the screen on"), "awake", true));
        s.addView(option(Ui.t("Wibracja przy zmianie", "Vibrate on a change"), "vibrate", true));
        String[] orient = { Ui.t("Automatycznie", "Automatic"), Ui.t("Pion", "Portrait"), Ui.t("Poziom", "Landscape") };
        TextView o = settingRow(Ui.t("Orientacja", "Orientation"), orient[prefs.getInt("orientation", 0)]);
        ((View) o.getParent()).setOnClickListener(v -> {
            int n = (prefs.getInt("orientation", 0) + 1) % 3;
            prefs.edit().putInt("orientation", n).apply();
            o.setText(orient[n]);
            applyOptions();
        });
        s.addView((View) o.getParent());
        String[] langs = { Ui.t("Jak w telefonie", "As the phone"), "Polski", "English" };
        TextView lang = settingRow(Ui.t("Język", "Language"), langs[Ui.language(this)]);
        ((View) lang.getParent()).setOnClickListener(v -> chooseLanguage(langs));
        s.addView((View) lang.getParent());
        TextView net = settingRow(Ui.t("Sieć sterownika", "Controller network"), prefs.getString("ssid", "TonexConfig"));
        ((View) net.getParent()).setOnClickListener(v -> editNetwork(net));
        s.addView((View) net.getParent());
        toolsBox.addView(s, Ui.wide(this, 10));

        toolsBox.addView(Ui.button(this, Ui.t("Kopiuj log połączenia", "Copy the connection log"), false,
                v -> copyLog()), Ui.wide(this, 22));
        toolsBox.addView(Ui.button(this, Ui.t("Rozłącz", "Disconnect"), false, v -> {
            Journal.add("disconnected by the user");
            rig = null;          // no automatic reconnect after this
            link.disconnect();
            showConnect(null);
        }), Ui.wide(this, 10));
        String app = "";
        try {
            app = getPackageManager().getPackageInfo(getPackageName(), 0).versionName;
        } catch (Exception ignored) {
        }
        TextView about = Ui.text(this, "ToneX Stage " + app + Ui.t(" · szybki kafelek „ToneX” w menu Androida łączy jednym stuknięciem",
                " · the \"ToneX\" quick settings tile connects with one tap"), 12, Ui.OFF, false);
        about.setLineSpacing(0, 1.3f);
        toolsBox.addView(about, Ui.wide(this, 16));
    }

    private View option(String name, String key, boolean initial) {
        LinearLayout r = Ui.row(this);
        r.setMinimumHeight(Ui.dp(this, 54));
        TextView t = Ui.text(this, name, 15, Ui.TEXT, true);
        r.addView(t, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        Switch sw = new Switch(this);
        sw.setChecked(prefs.getBoolean(key, initial));
        int[][] states = { { android.R.attr.state_checked }, {} };
        sw.setThumbTintList(new ColorStateList(states, new int[] { Color.WHITE, 0xFF999999 }));
        sw.setTrackTintList(new ColorStateList(states, new int[] { Ui.ACCENT, 0xFF3A3530 }));
        sw.setOnCheckedChangeListener((b, on) -> { prefs.edit().putBoolean(key, on).apply(); applyOptions(); });
        r.addView(sw);
        r.setOnClickListener(v -> sw.toggle());
        return r;
    }

    private TextView settingRow(String name, String value) {
        LinearLayout r = Ui.row(this);
        r.setMinimumHeight(Ui.dp(this, 54));
        r.addView(Ui.text(this, name, 15, Ui.TEXT, true), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        TextView v = Ui.text(this, value, 14, Ui.ACCENT, true);
        r.addView(v);
        return v;
    }

    private void editNetwork(TextView shown) {
        LinearLayout f = Ui.column(this);
        f.setPadding(Ui.dp(this, 22), Ui.dp(this, 8), Ui.dp(this, 22), 0);
        EditText ssid = new EditText(this);
        ssid.setText(prefs.getString("ssid", "TonexConfig"));
        ssid.setHint("SSID");
        EditText pass = new EditText(this);
        pass.setText(prefs.getString("password", "12345678"));
        pass.setHint(Ui.t("Hasło", "Password"));
        pass.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
        f.addView(ssid);
        f.addView(pass);
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Sieć sterownika", "Controller network"))
                .setMessage(Ui.t("Tak jak na stronie ustawień TonexOneController. Domyślnie TonexConfig / 12345678.",
                        "As on the settings page of TonexOneController. By default TonexConfig / 12345678."))
                .setView(f)
                .setPositiveButton("OK", (d, w) -> {
                    prefs.edit().putString("ssid", ssid.getText().toString().trim())
                            .putString("password", pass.getText().toString()).apply();
                    shown.setText(prefs.getString("ssid", "TonexConfig"));
                })
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show();
    }

    private void refreshTools() {
        if (rig != null) versionLine.setText(Ui.t("Firmware sterownika: ", "Controller firmware: ") + rig.version);
        renderUpdates();
        autoCheck();
    }

    private void pick(int code, String type) {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType(type);
        startActivityForResult(i, code);
    }

    private void saveBackup() {
        toast(Ui.t("Czytam ustawienia…", "Reading the settings…"));
        link.get("/stage/backup", 8000, (text, error) -> {
            if (text == null || !text.startsWith("TONEXSTAGE-BACKUP")) {
                alert(Ui.t("Nie udało się odczytać ustawień", "Could not read the settings"),
                        error != null ? error : Ui.t("To firmware nie obsługuje kopii (potrzebne 1.1.0 lub nowsze).",
                                "This firmware has no backup (1.1.0 or newer is needed)."));
                return;
            }
            backupText = text;
            Intent i = new Intent(Intent.ACTION_CREATE_DOCUMENT);
            i.addCategory(Intent.CATEGORY_OPENABLE);
            i.setType("text/plain");
            i.putExtra(Intent.EXTRA_TITLE, "ToneX-Stage-" + new java.text.SimpleDateFormat("yyyy-MM-dd", Locale.ROOT)
                    .format(new java.util.Date()) + ".backup");
            startActivityForResult(i, SAVE_BACKUP);
        });
    }

    @Override
    protected void onActivityResult(int code, int result, Intent data) {
        super.onActivityResult(code, result, data);
        if (result != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        try {
            if (code == SAVE_BACKUP && backupText != null) {
                try (OutputStream o = getContentResolver().openOutputStream(uri)) {
                    o.write(backupText.getBytes(StandardCharsets.UTF_8));
                }
                toast(Ui.t("Kopia zapisana", "Backup saved"));
            } else if (code == OPEN_BACKUP) {
                byte[] body = readAll(uri, 64 * 1024);
                if (!new String(body, 0, Math.min(body.length, 17), StandardCharsets.UTF_8).equals("TONEXSTAGE-BACKUP")) {
                    alert(Ui.t("To nie jest kopia ustawień", "This is not a settings backup"), null);
                    return;
                }
                new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                        .setTitle(Ui.t("Przywrócić ustawienia?", "Restore the settings?"))
                        .setMessage(Ui.t("Obecne ustawienia sterownika zostaną zastąpione, a sterownik uruchomi się ponownie.",
                                "The current settings are replaced and the controller restarts."))
                        .setPositiveButton(Ui.t("Przywróć", "Restore"), (d, w) -> restore(body))
                        .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show();
            } else if (code == PICK_FIRMWARE) {
                byte[] fw = readAll(uri, 4 * 1024 * 1024);
                checkFirmware(fw);
            }
        } catch (Exception e) {
            alert(Ui.t("Błąd pliku", "File error"), e.getMessage());
        }
    }

    private byte[] readAll(Uri uri, int max) throws Exception {
        try (InputStream in = getContentResolver().openInputStream(uri)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] b = new byte[16384];
            for (int n; (n = in.read(b)) > 0; ) {
                out.write(b, 0, n);
                if (out.size() > max) throw new Exception(Ui.t("Plik jest za duży", "The file is too large"));
            }
            return out.toByteArray();
        }
    }

    private void restore(byte[] body) {
        busy = true;
        link.post("/stage/restore", body, 15000, null, (text, error) -> {
            busy = false;
            if (text != null && text.startsWith("ok")) {
                alert(Ui.t("Ustawienia przywrócone", "Settings restored"),
                        Ui.t("Sterownik uruchamia się ponownie. Połącz się za chwilę.", "The controller restarts. Connect again in a moment."));
                reconnectLater();
            } else {
                alert(Ui.t("Nie udało się przywrócić", "Restore failed"), error);
            }
        });
    }

    /** The version in the header of the image, and the board it is for */
    private void checkFirmware(byte[] fw) {
        String version = fw.length > 80 && (fw[0] & 0xFF) == 0xE9 ? new String(fw, 48, 32, StandardCharsets.US_ASCII).split("\0")[0] : "";
        String running = rig != null ? rig.version : "";
        String board = running.lastIndexOf('-') > 0 ? running.substring(0, running.lastIndexOf('-') + 1) : "";
        if (version.isEmpty() || (!board.isEmpty() && !version.startsWith(board))) {
            alert(Ui.t("To nie jest firmware dla tego sterownika", "This is not a firmware for this controller"),
                    Ui.t("Wybierz plik „…-update-0x10000.bin” z wydania dla tej płytki. Pełny plik „…-full.bin” wgrywa się tylko przez USB.",
                            "Choose the \"…-update-0x10000.bin\" file of the release for this board. The \"…-full.bin\" file goes over USB only."));
            return;
        }
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Wgrać ", "Install ") + version.substring(board.length()) + "?")
                .setMessage(Ui.t("Teraz: ", "Now: ") + running + "\n" + Ui.t("Nowy: ", "New: ") + version + "\n\n"
                        + Ui.t("Nie wyłączaj sterownika w trakcie. Ustawienia zostają.", "Do not switch the controller off meanwhile. The settings stay."))
                .setPositiveButton(Ui.t("Wgraj", "Install"), (d, w) -> upload(fw))
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null).show();
    }

    private void upload(byte[] fw) {
        busy = true;
        updateBar.setVisibility(View.VISIBLE);
        updateBar.setProgress(0);
        updateText.setText(Ui.t("Wysyłam firmware…", "Sending the firmware…"));
        link.post("/stage/ota", fw, 60000, (done, total) -> updateBar.setProgress((int) (done * 1000 / total)), (text, error) -> {
            busy = false;
            updateBar.setVisibility(View.GONE);
            if ("ok".equals(text)) {
                updateText.setText(Ui.t("Gotowe. Sterownik uruchamia się z nowym firmware.", "Done. The controller starts the new firmware."));
                reconnectLater();
            } else {
                updateText.setText(Ui.t("Nie udało się: ", "Failed: ") + error);
            }
        });
    }

    private void reconnectLater() {
        link.disconnect();
        showConnect(Ui.t("Sterownik uruchamia się ponownie… łączę za chwilę.", "The controller restarts… connecting in a moment."));
        main.postDelayed(this::startConnect, 9000);
    }

    private void toast(String s) {
        android.widget.Toast.makeText(this, s, android.widget.Toast.LENGTH_SHORT).show();
    }

    private void chooseLanguage(String[] langs) {
        if (busy) return;   // an update is running: its screen stays as it is
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Język", "Language"))
                .setSingleChoiceItems(langs, Ui.language(this), (d, which) -> {
                    d.dismiss();
                    if (which == Ui.language(this)) return;
                    Ui.setLanguage(this, which);
                    rebuildUi();
                })
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null)
                .show();
    }

    /** A language changed in the settings of the system while the app runs */
    @Override
    public void onConfigurationChanged(Configuration c) {
        super.onConfigurationChanged(c);
        boolean pl = Ui.resolve(this);
        if (pl != Ui.polish) {
            Ui.polish = pl;
            rebuildUi();
        }
    }

    /**
     * The screens again in the new language, in place: the activity is not restarted, so the connection to the
     * controller stays, and so do the tab, the Stage mode and the state.
     */
    private void rebuildUi() {
        if (busy) return;
        boolean wasConnected = connected != null && connected.getVisibility() == View.VISIBLE && rig != null;
        boolean wasStage = stageMode;
        int wasTab = tab;
        if (editor != null) editor.close();
        if (stageMode) setStageMode(false);
        main.removeCallbacks(poller);
        if (panel != null) panel.destroy();
        root.removeAllViews();
        buildConnect();
        buildConnected();
        editor = new BlockEditor(this, this);
        root.addView(editor);
        applyOptions();
        if (wasConnected && link.up()) {
            connectScreen.setVisibility(View.GONE);
            connected.setVisibility(View.VISIBLE);
            selectTab(wasTab);
            refresh();
            if (wasStage) setStageMode(true);
            poll();
            // the names of the switches (On / Off) of the editor come from the catalog: read again
            loadCatalog();
        } else {
            showConnect(null);
        }
        root.requestApplyInsets();
    }

    private void confirmWifiOff() {
        if (busy || !link.up()) return;
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert)
                .setTitle(Ui.t("Wyłączyć Wi-Fi sterownika?", "Switch the controller Wi-Fi off?"))
                .setMessage(Ui.t(
                        "Aplikacja straci połączenie. Wi-Fi włączysz przełącznikiem Wi-Fi na stronie Pedał (4.3B) albo przytrzymując oba przyciski nożne przez 3 s.",
                        "The app loses the connection. Switch the Wi-Fi on with the Wi-Fi switch on the Pedal page (4.3B) or by holding both footswitches for 3 s."))
                .setPositiveButton(Ui.t("Wyłącz", "Switch off"), (d, x) -> wifiOffNow())
                .setNegativeButton(Ui.t("Anuluj", "Cancel"), null)
                .show();
    }

    /** "1.1.3" from "tonex-ws43b-1.1.3": {1, 1, 3}; null when there is no version in it */
    static int[] versionOf(String text) {
        java.util.regex.Matcher m = java.util.regex.Pattern.compile("(\\d+)\\.(\\d+)\\.(\\d+)").matcher(text == null ? "" : text);
        int[] v = null;
        while (m.find())
            v = new int[] { Integer.parseInt(m.group(1)), Integer.parseInt(m.group(2)), Integer.parseInt(m.group(3)) };
        return v;
    }

    static boolean atLeast(int[] v, int a, int b, int c) {
        if (v[0] != a) return v[0] > a;
        if (v[1] != b) return v[1] > b;
        return v[2] >= c;
    }

    private void wifiNotOff(String extra) {
        wifiOff = false;
        poll();
        alert(Ui.t("Nie wyłączono Wi-Fi", "The Wi-Fi was not switched off"),
                Ui.t("To firmware sterownika nie zna tej komendy. Potrzebna jest wersja 1.1.3 lub nowsza.",
                        "The firmware of the controller does not know this command. Version 1.1.3 or newer is needed.")
                        + (extra == null || extra.isEmpty() ? "" : "\n\n" + extra));
    }

    /** "n 0" (firmware 1.1.3): the controller answers, then drops its network about half a second later */
    private void wifiOffNow() {
        int[] v = rig != null ? versionOf(rig.version) : null;
        if (v != null && !atLeast(v, 1, 1, 3)) {
            alert(Ui.t("Nie wyłączono Wi-Fi", "The Wi-Fi was not switched off"),
                    Ui.t("Sterownik ma firmware " + v[0] + "." + v[1] + "." + v[2] + ". Wyłączanie Wi-Fi z aplikacji działa od wersji 1.1.3.",
                            "The controller has firmware " + v[0] + "." + v[1] + "." + v[2] + ". Switching the Wi-Fi off from the app works from 1.1.3."));
            return;
        }
        wifiOff = true;
        main.removeCallbacks(poller);
        link.send("n 0", (text, error) -> {
            if (error != null && error.startsWith("refused")) {
                wifiNotOff(error.substring("refused: ".length()));
                return;
            }
            // taken, or the network went before the answer: it should be gone in a moment. If the controller
            // still answers after that, it did not know the command.
            main.postDelayed(() -> {
                if (!wifiOff) return;
                if (!link.up()) { wifiIsOff(); return; }
                link.state((state, gone) -> {
                    if (!wifiOff) return;
                    if (state != null) wifiNotOff(null);
                    else wifiIsOff();
                });
            }, 1500);
        });
    }

    private void wifiIsOff() {
        if (!wifiOff) return;
        link.disconnect();
        rig = null;
        catalog = null;
        if (editor != null) editor.close();
        showConnect(Ui.t(
                "Wi-Fi sterownika jest wyłączone.\nWłączysz je przełącznikiem Wi-Fi na stronie Pedał (4.3B) albo przytrzymując oba przyciski nożne przez 3 s. Potem stuknij POŁĄCZ.",
                "The Wi-Fi of the controller is off.\nSwitch it on with the Wi-Fi switch on the Pedal page (4.3B) or by holding both footswitches for 3 s. Then tap CONNECT."),
                false);
    }

    private void alert(String title, String message) {
        new AlertDialog.Builder(this, android.R.style.Theme_DeviceDefault_Dialog_Alert).setTitle(title).setMessage(message)
                .setPositiveButton("OK", null).show();
    }
}
