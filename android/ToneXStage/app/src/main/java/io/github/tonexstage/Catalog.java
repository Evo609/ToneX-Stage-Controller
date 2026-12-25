package io.github.tonexstage;

import org.json.JSONArray;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** What the controller reports at /stage/catalog: the models and parameters of every kind of block (CATALOG.md). */
final class Catalog {
    static final class Param {
        int id, min, max, step = 1, decimals;
        String name, unit = "";
        boolean scaled;
        double lo, hi;
        String[] options;

        // ---- what the editor shows by its own buttons with firmware 1.1.7 (PRE/POST, SYNC, the note)

        private static String low(String s) {
            return s == null ? "" : s.trim().toLowerCase(Locale.ROOT);
        }

        /** The position of the block: Pre | Post */
        boolean isPrePost() {
            if (options != null && options.length == 2 && low(options[0]).equals("pre") && low(options[1]).equals("post"))
                return true;
            return low(name).equals("pre/post");
        }

        /** The switch of the sync with the tempo */
        boolean isSyncSwitch() {
            return low(name).equals("sync") && max - min == 1;
        }

        /** The list of the notes (the time signature) */
        boolean isSignature() {
            String n = low(name);
            if (n.contains("signature") || n.contains("metrum") || n.contains("division")) return true;
            // a list of fractions: 1/4, 1/8 ...
            return options != null && options.length >= 6 && low(options[0]).matches("\\d+/\\d+.*");
        }

        /** What the note replaces while the sync is on: Time of a delay, Rate or Speed of a modulation */
        boolean isTimeLike() {
            String n = low(name);
            return n.equals("time") || n.equals("rate") || n.equals("speed");
        }

        /** The value as the pedal shows it: "4.5 s", "Post", "37 %". */
        String show(int raw) {
            if (options != null) {
                int i = raw - min;
                return i >= 0 && i < options.length ? options[i] : String.valueOf(raw);
            }
            String v;
            if (scaled && max != min) {
                double x = lo + (hi - lo) * (raw - min) / (double) (max - min);
                v = String.format(Locale.ROOT, "%." + Math.max(0, decimals) + "f", x);
            } else {
                v = String.valueOf(raw);
            }
            return unit.isEmpty() ? v : v + " " + unit;
        }
    }

    static final class Model {
        int value;
        String name;
        final List<Param> params = new ArrayList<>();
    }

    static final class Kind {
        String category = "", key = "";
        int code;           // the IK number of the block: 1 gate ... 32 amp, 33 cab
        int model = -1;
        final List<Model> models = new ArrayList<>();

        /** The model the block has now, by the value of its model parameter */
        Model current(Rig r) {
            if (models.isEmpty()) return null;
            if (model < 0 || r == null || !r.known[clamp(model)]) return models.get(0);
            int v = r.params[clamp(model)];
            for (Model m : models)
                if (m.value == v) return m;
            return models.get(0);
        }
    }

    final List<Kind> kinds = new ArrayList<>();

    /**
     * What the editor leaves out of a block: with firmware 1.1.7 the buttons PRE/POST and SYNC with the note stand in
     * place of the same switches of the catalog (and Time, Rate or Speed while the sync is on), and the ToneX Pedal
     * has no bypass of the pedal (19) and no direct monitoring (26): they are not in its state.
     */
    static boolean hides(Param p, Rig.Block block, Rig state) {
        boolean newer = state != null && (state.hasNum || !state.pedal.isEmpty());
        if (newer && (p.id == Rig.BYPASS || p.id == 26) && !state.known[p.id]) return true;
        if (block == null) return false;
        if (block.post >= 0 && p.isPrePost()) return true;
        if (block.sync >= 0) {
            if (p.isSyncSwitch() || p.isSignature()) return true;
            if (block.sync == 1 && p.isTimeLike()) return true;
        }
        return false;
    }

    static int clamp(int id) {
        return Math.max(0, Math.min(Rig.IDS - 1, id));
    }

    /**
     * Two forms are read: the one of CATALOG.md and the one of firmware 1.1.1 (category as the IK number, a "key",
     * "model_param", models with "index", parameters with "type" switch / select / range and the real range lo-hi).
     */
    static Catalog parse(String json) throws Exception {
        JSONObject o = new JSONObject(json);
        Catalog c = new Catalog();
        JSONArray cats = o.optJSONArray("categories");
        if (cats == null) throw new Exception("no categories");
        for (int i = 0; i < cats.length(); i++) {
            JSONObject k = cats.getJSONObject(i);
            Kind kind = new Kind();
            Object cat = k.opt("category");
            if (cat instanceof Number) {
                kind.code = ((Number) cat).intValue();
                kind.category = k.optString("name", k.optString("key", ""));
            } else {
                kind.category = k.optString("category", "");
                kind.code = Rig.categoryCode(kind.category);
            }
            kind.key = k.optString("key", "");
            kind.model = id(k, "model_param", id(k, "model", -1));
            JSONArray ms = k.optJSONArray("models");
            for (int j = 0; ms != null && j < ms.length(); j++) {
                JSONObject m = ms.getJSONObject(j);
                Model model = new Model();
                model.value = m.has("index") ? m.optInt("index", j) : m.optInt("value", j);
                model.name = m.optString("name", "");
                JSONArray ps = m.optJSONArray("params");
                for (int n = 0; ps != null && n < ps.length(); n++) {
                    Param q = param(ps.getJSONObject(n));
                    if (q != null) model.params.add(q);
                }
                kind.models.add(model);
            }
            if (!kind.category.isEmpty() || kind.code != 0 || !kind.key.isEmpty()) c.kinds.add(kind);
        }
        return c;
    }

    /** An id field: a number in range, or none (null, missing, 0 as "none" in the firmware's form) */
    private static int id(JSONObject o, String name, int none) {
        Object v = o.opt(name);
        if (!(v instanceof Number)) return none;
        int id = ((Number) v).intValue();
        return id > 0 && id < Rig.IDS ? id : none;
    }

    private static Param param(JSONObject p) throws Exception {
        Param q = new Param();
        q.id = p.getInt("id");
        if (q.id < 0 || q.id >= Rig.IDS) return null;
        q.name = p.optString("name", "#" + q.id);
        String type = p.optString("type", "");
        q.min = p.optInt("min", 0);
        q.max = p.optInt("max", type.equals("switch") ? 1 : 127);
        if (q.max <= q.min) return null;
        q.step = Math.max(1, p.optInt("step", 1));
        q.unit = p.optString("unit", "");
        JSONArray opts = p.optJSONArray("options");
        if (opts != null && opts.length() > 0) {
            q.options = new String[opts.length()];
            for (int x = 0; x < opts.length(); x++) q.options[x] = opts.getString(x);
        } else if (type.equals("switch")) {
            q.options = new String[] { Ui.t("Wył.", "Off"), Ui.t("Wł.", "On") };
        }
        // a range shown in the units of the pedal; a list (select) shows its number, so no scaling there
        if (!type.equals("select") && !type.equals("switch") && p.has("lo") && p.has("hi")) {
            q.lo = p.getDouble("lo");
            q.hi = p.getDouble("hi");
            if (q.hi != q.lo) {
                q.scaled = true;
                double span = Math.abs(q.hi - q.lo);
                q.decimals = p.has("decimals") ? p.optInt("decimals", 0) : span <= 2 ? 2 : span <= 20 ? 1 : 0;
            }
        }
        return q;
    }

    /** The kind of a block of /stage/state: by its IK number, else by its name */
    Kind kind(Rig.Block b) {
        if (b == null) return null;
        for (Kind k : kinds)
            if (k.code != 0 && k.code == b.category) return k;
        return kind(b.categoryName);
    }

    /** By name: "Reverb", or the key of the firmware ("reverb", "amp") */
    Kind kind(String category) {
        if (category == null) return null;
        String n = category.trim();
        for (Kind k : kinds)
            if (k.category.equalsIgnoreCase(n) || k.key.equalsIgnoreCase(n)) return k;
        int code = Rig.categoryCode(n);
        if (code != 0)
            for (Kind k : kinds) if (k.code == code) return k;
        return null;
    }

    /** Gain, Bass, Mid, Treble, Volume: the Amp when the firmware has no catalog */
    static Kind defaultAmp() {
        Kind k = new Kind();
        k.category = "Amp";
        k.code = 32;
        Model m = new Model();
        m.name = "Amp";
        String[] names = { "Gain", "Bass", "Mid", "Treble", "Volume" };
        for (int i = 0; i < 5; i++) {
            Param p = new Param();
            p.id = Rig.GAIN + i;
            p.name = names[i];
            p.min = 0;
            p.max = 127;
            // shown 0-100, as the bars of the Stage
            p.scaled = true;
            p.lo = 0;
            p.hi = 100;
            m.params.add(p);
        }
        k.models.add(m);
        return k;
    }
}
