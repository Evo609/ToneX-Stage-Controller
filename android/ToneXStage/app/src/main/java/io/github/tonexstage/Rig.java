package io.github.tonexstage;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.List;

/** What the controller reports at /stage/state. */
final class Rig {
    static final int GAIN = 14, BASS = 15, MID = 16, TREBLE = 17, VOLUME = 18, BYPASS = 19, BPM = 27;

    static final class Preset {
        String name;
        boolean on;
    }

    static final class Block {
        int id;
        boolean on;
        int category;
        String categoryName;
        String model;
    }

    boolean ready;
    boolean connected;
    int slot;
    String version = "";
    final List<Preset> presets = new ArrayList<>();
    // ids 0-99 as before, 100 and on every parameter of the pedal (firmware 1.1.1)
    static final int IDS = 256;
    final int[] params = new int[IDS];
    final boolean[] known = new boolean[IDS];
    final List<Block> blocks = new ArrayList<>();
    int[] skins = new int[0];

    static Rig parse(String json) throws Exception {
        JSONObject o = new JSONObject(json);
        Rig r = new Rig();
        r.ready = o.optInt("ready") != 0;
        r.connected = o.optInt("connected") != 0;
        r.slot = o.optInt("slot");
        r.version = o.optString("version", "");
        JSONArray p = o.optJSONArray("presets");
        for (int i = 0; p != null && i < p.length(); i++) {
            JSONObject x = p.getJSONObject(i);
            Preset q = new Preset();
            q.name = x.optString("name", "");
            q.on = x.optInt("on") != 0;
            r.presets.add(q);
        }
        JSONObject k = o.optJSONObject("params");
        if (k != null) {
            JSONArray names = k.names();
            for (int i = 0; names != null && i < names.length(); i++) {
                int id = Integer.parseInt(names.getString(i));
                if (id >= 0 && id < IDS) {
                    r.params[id] = k.getInt(names.getString(i));
                    r.known[id] = true;
                }
            }
        }
        JSONArray b = o.optJSONArray("blocks");
        for (int i = 0; b != null && i < b.length(); i++) {
            JSONObject x = b.getJSONObject(i);
            Block q = new Block();
            q.id = x.optInt("id");
            q.on = x.optInt("on") != 0;
            q.categoryName = x.optString("category", "");
            q.model = x.optString("model", "");
            q.category = category(q.categoryName);
            r.blocks.add(q);
        }
        JSONArray s = o.optJSONArray("skins");
        if (s != null) {
            r.skins = new int[s.length()];
            for (int i = 0; i < s.length(); i++)
                r.skins[i] = s.getInt(i);
        }
        return r;
    }

    static int categoryCode(String name) {
        return category(name);
    }

    /** The IK block numbers, from the names the controller sends */
    private static int category(String name) {
        String n = name.toLowerCase();
        if (n.contains("gate")) return 1;
        if (n.contains("comp")) return 2;
        if (n.equals("eq") || n.contains("eq")) return 4;
        if (n.contains("cab")) return 33;
        if (n.contains("amp")) return 32;
        if (n.contains("mod")) return 6;
        if (n.contains("delay")) return 9;
        if (n.contains("reverb")) return 10;
        return 0;
    }

    String presetName(int i) {
        if (i < 0 || i >= presets.size()) return "";
        String n = presets.get(i).name;
        return n.isEmpty() ? Ui.t("Bez nazwy", "Unnamed") : n;
    }

    int presetCount() {
        return presets.isEmpty() ? 20 : presets.size();
    }

    /** The next or previous preset that holds a sound, round the end */
    int step(int direction) {
        int n = presetCount();
        for (int k = 1; k <= n; k++) {
            int i = ((slot + direction * k) % n + n) % n;
            if (i < presets.size() && presets.get(i).on)
                return i;
        }
        return slot;
    }

    int bpm() {
        return 40 + (params[BPM] * 200 + 63) / 127;
    }

    int skin(int preset) {
        return (preset >= 0 && preset < skins.length) ? skins[preset] : 255;
    }

    /** What plays, short enough for a tile: "Plate", "Tape", "VIR Cab" */
    static String shortModel(Block b) {
        String m = b.model == null ? "" : b.model;
        int cut = m.indexOf('(');
        if (cut > 0) m = m.substring(0, cut).trim();
        switch (b.category) {
            case 1: return "Gate";
            case 2: return "Comp";
            case 4: return "EQ";
            case 32: return "Amp";
            case 33: return m.startsWith("VIR") ? "VIR Cab" : m.startsWith("No") ? "No Cab" : "Cab";
            case 9: return m.startsWith("Tape") ? "Tape" : "Digital";
            default: return m.isEmpty() || m.equals("?") ? b.categoryName : m;
        }
    }
}
