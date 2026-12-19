package io.github.tonexstage;

import android.content.Context;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.view.Gravity;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.SeekBar;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.List;

/**
 * The settings of one block, over the Stage: held on a tile, it shows the models of the block and the parameters
 * of the one chosen, from the catalog of the controller. Changes go to the pedal as they are made.
 */
final class BlockEditor extends FrameLayout {
    interface Actions {
        void param(int id, int value);
        void toggle(Rig.Block block);
        void ampPicture();
        void closed();
    }

    private final Actions actions;
    private final Handler main = new Handler(Looper.getMainLooper());
    private final LinearLayout card, models, list;
    private final TextView title, onOff, note;
    private final View picture;

    private Rig.Block block;        // null for the Amp when the pedal reports no Amp block
    private Catalog.Kind kind;
    private Catalog.Model shown;
    private int slot = -1;
    private boolean amp;
    private Rig last;
    private final List<Row> rows = new ArrayList<>();
    // a value moved here wins over the state for a moment: the state may still have the one before
    private final long[] touched = new long[Rig.IDS];
    private final int[] mine = new int[Rig.IDS];

    private final class Row {
        Catalog.Param p;
        TextView value;
        SeekBar bar;
        LinearLayout choices;
    }

    BlockEditor(Context c, Actions a) {
        super(c);
        actions = a;
        setBackgroundColor(0xB0000000);
        setClickable(true);
        setOnClickListener(v -> close());
        setVisibility(GONE);

        // at most three quarters of the screen: the Stage stays in sight above
        card = new LinearLayout(c) {
            @Override
            protected void onMeasure(int w, int h) {
                int most = BlockEditor.this.getHeight() > 0 ? BlockEditor.this.getHeight() * 3 / 4
                        : getResources().getDisplayMetrics().heightPixels * 3 / 4;
                int size = MeasureSpec.getMode(h) == MeasureSpec.UNSPECIFIED ? most : Math.min(most, MeasureSpec.getSize(h));
                super.onMeasure(w, MeasureSpec.makeMeasureSpec(size, MeasureSpec.AT_MOST));
            }
        };
        card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(Ui.round(Ui.PANEL, Ui.LINE, 18, c));
        card.setPadding(Ui.dp(c, 18), Ui.dp(c, 14), Ui.dp(c, 18), Ui.dp(c, 18));
        card.setClickable(true);      // a tap on the card does not close it

        LinearLayout head = Ui.row(c);
        title = Ui.text(c, "", 22, Ui.TEXT, true);
        head.addView(title, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        onOff = Ui.text(c, "", 13, Ui.TEXT, true);
        onOff.setGravity(Gravity.CENTER);
        onOff.setPadding(Ui.dp(c, 14), Ui.dp(c, 8), Ui.dp(c, 14), Ui.dp(c, 8));
        onOff.setOnClickListener(v -> {
            if (block == null) return;
            block.on = !block.on;
            performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
            actions.toggle(block);
            showOnOff();
        });
        head.addView(onOff);
        TextView x = Ui.text(c, "✕", 20, Ui.MUTED, true);
        x.setPadding(Ui.dp(c, 16), Ui.dp(c, 6), Ui.dp(c, 4), Ui.dp(c, 6));
        x.setOnClickListener(v -> close());
        head.addView(x);
        card.addView(head);

        picture = Ui.button(c, Ui.t("Zmień obrazek", "Change picture"), false, v -> actions.ampPicture());
        card.addView(picture, Ui.wide(c, 12));

        HorizontalScrollView hs = new HorizontalScrollView(c);
        hs.setHorizontalScrollBarEnabled(false);
        models = Ui.row(c);
        hs.addView(models);
        card.addView(hs, Ui.wide(c, 12));

        note = Ui.text(c, "", 14, Ui.MUTED, false);
        note.setLineSpacing(0, 1.3f);
        card.addView(note, Ui.wide(c, 12));

        ScrollView scroll = new ScrollView(c);
        list = Ui.column(c);
        scroll.addView(list);
        card.addView(scroll, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1));

        LayoutParams lp = new LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.BOTTOM);
        lp.setMargins(Ui.dp(c, 8), 0, Ui.dp(c, 8), Ui.dp(c, 8));
        addView(card, lp);
    }

    boolean open() {
        return getVisibility() == VISIBLE;
    }

    /** Opens the block; kind null: the firmware has no catalog (or none for this block). */
    private String why = "";

    /** Replaces the text shown when the block has no settings */
    void note(String text) {
        why = text;
        if (rows.isEmpty()) {
            note.setVisibility(VISIBLE);
            note.setText(text);
        }
    }

    Rig.Block block() {
        return block;
    }

    void show(Rig r, Rig.Block b, Catalog.Kind k, boolean isAmp, String whyNone) {
        why = whyNone == null ? "" : whyNone;
        block = b;
        kind = k;
        amp = isAmp;
        slot = r != null ? r.slot : -1;
        last = r;
        shown = null;
        java.util.Arrays.fill(touched, 0);
        title.setText(b != null ? Rig.shortModel(b) : "Amp");
        picture.setVisibility(isAmp ? VISIBLE : GONE);
        showOnOff();
        build(r);
        setVisibility(VISIBLE);
    }

    void close() {
        if (!open()) return;
        setVisibility(GONE);
        main.removeCallbacksAndMessages(null);
        actions.closed();
    }

    private void showOnOff() {
        onOff.setVisibility(block != null ? VISIBLE : GONE);
        if (block == null) return;
        onOff.setText(block.on ? Ui.t("WŁ.", "ON") : Ui.t("WYŁ.", "OFF"));
        onOff.setTextColor(block.on ? 0xFF111111 : Ui.MUTED);
        onOff.setBackground(block.on ? Ui.round(Ui.effectColor(block.category), 0, 12, getContext())
                : Ui.round(0, 0xFF3C3C3C, 12, getContext()));
    }

    /** The chips of the models and the rows of the chosen one */
    private void build(Rig r) {
        Context c = getContext();
        models.removeAllViews();
        list.removeAllViews();
        rows.clear();
        if (kind == null || kind.models.isEmpty()) {
            note.setVisibility(VISIBLE);
            note.setText(why);
            models.setVisibility(GONE);
            return;
        }
        shown = kind.current(r);
        if (kind.model >= 0 && kind.models.size() > 1) {
            models.setVisibility(VISIBLE);
            for (Catalog.Model m : kind.models) {
                boolean on = m == shown;
                TextView chip = Ui.text(c, m.name, 13, on ? 0xFF111111 : Ui.TEXT, true);
                chip.setGravity(Gravity.CENTER);
                chip.setPadding(Ui.dp(c, 14), Ui.dp(c, 10), Ui.dp(c, 14), Ui.dp(c, 10));
                Ui.pressable(chip, on ? Ui.round(Ui.ACCENT, 0, 12, c) : Ui.round(0, 0xFF3C3C3C, 12, c));
                chip.setOnClickListener(v -> chooseModel(m));
                LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.WRAP_CONTENT,
                        ViewGroup.LayoutParams.WRAP_CONTENT);
                lp.rightMargin = Ui.dp(c, 8);
                models.addView(chip, lp);
            }
        } else {
            models.setVisibility(GONE);
        }
        note.setVisibility(shown.params.isEmpty() ? VISIBLE : GONE);
        note.setText(Ui.t("Ten model nie ma ustawień.", "This model has no settings."));
        for (Catalog.Param p : shown.params) list.addView(row(p, r));
    }

    private void chooseModel(Catalog.Model m) {
        if (m == shown || kind.model < 0) return;
        performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
        set(kind.model, m.value);
        // show it before the state brings it back: the last state, with the new model
        Rig r = new Rig();
        if (last != null) {
            System.arraycopy(last.params, 0, r.params, 0, Rig.IDS);
            System.arraycopy(last.known, 0, r.known, 0, Rig.IDS);
        }
        r.params[kind.model] = m.value;
        r.known[kind.model] = true;
        build(r);
    }

    private View row(Catalog.Param p, Rig r) {
        Context c = getContext();
        Row row = new Row();
        row.p = p;
        LinearLayout box = Ui.column(c);
        box.setPadding(0, Ui.dp(c, 14), 0, 0);
        LinearLayout top = Ui.row(c);
        TextView name = Ui.text(c, p.name, 14, Ui.MUTED, true);
        top.addView(name, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1));
        row.value = Ui.text(c, "", 16, Ui.TEXT, true);
        top.addView(row.value);
        box.addView(top);

        int v = value(p, r);
        if (p.options != null) {
            row.choices = Ui.row(c);
            for (int i = 0; i < p.options.length; i++) {
                final int raw = p.min + i;
                TextView o = Ui.text(c, p.options[i], 13, Ui.TEXT, true);
                o.setGravity(Gravity.CENTER);
                o.setPadding(Ui.dp(c, 12), Ui.dp(c, 10), Ui.dp(c, 12), Ui.dp(c, 10));
                o.setOnClickListener(x -> { set(p.id, raw); paint(row, raw); });
                LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1);
                lp.rightMargin = Ui.dp(c, 8);
                lp.topMargin = Ui.dp(c, 8);
                row.choices.addView(o, lp);
            }
            box.addView(row.choices);
        } else {
            LinearLayout line = Ui.row(c);
            line.addView(stepper(c, "−", row, -1));
            row.bar = new SeekBar(c);
            row.bar.setMin(p.min);
            row.bar.setMax(p.max);
            row.bar.setProgressTintList(android.content.res.ColorStateList.valueOf(Ui.ACCENT));
            row.bar.setThumbTintList(android.content.res.ColorStateList.valueOf(Ui.ACCENT));
            row.bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() {
                @Override
                public void onProgressChanged(SeekBar s, int raw, boolean user) {
                    if (!user) return;
                    raw = p.min + Math.round((raw - p.min) / (float) p.step) * p.step;
                    set(p.id, Math.min(p.max, raw));
                    row.value.setText(p.show(Math.min(p.max, raw)));
                }

                @Override
                public void onStartTrackingTouch(SeekBar s) {
                    s.getParent().requestDisallowInterceptTouchEvent(true);
                }

                @Override
                public void onStopTrackingTouch(SeekBar s) {
                }
            });
            line.addView(row.bar, new LinearLayout.LayoutParams(0, Ui.dp(c, 44), 1));
            line.addView(stepper(c, "+", row, 1));
            box.addView(line, Ui.wide(c, 4));
        }
        paint(row, v);
        rows.add(row);
        return box;
    }

    /** − and +: one step a tap, held they go on */
    private View stepper(Context c, String s, Row row, int direction) {
        TextView t = Ui.text(c, s, 22, Ui.TEXT, true);
        t.setGravity(Gravity.CENTER);
        Ui.pressable(t, Ui.round(0, 0xFF3C3C3C, 12, c));
        final Runnable[] again = new Runnable[1];
        again[0] = () -> {
            nudge(row, direction);
            main.postDelayed(again[0], 80);
        };
        t.setOnTouchListener((v, e) -> {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    v.setPressed(true);
                    nudge(row, direction);
                    main.postDelayed(again[0], 450);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    v.setPressed(false);
                    main.removeCallbacks(again[0]);
                    return true;
                default:
                    return true;
            }
        });
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(Ui.dp(c, 48), Ui.dp(c, 44));
        t.setLayoutParams(lp);
        return t;
    }

    private void nudge(Row row, int direction) {
        Catalog.Param p = row.p;
        int now = SystemClock.uptimeMillis() < touched[p.id] ? mine[p.id] : row.bar.getProgress();
        int v = Math.max(p.min, Math.min(p.max, now + direction * p.step));
        set(p.id, v);
        paint(row, v);
    }

    private void set(int id, int value) {
        touched[id] = SystemClock.uptimeMillis() + 1500;
        mine[id] = value;
        actions.param(id, value);
    }

    private int value(Catalog.Param p, Rig r) {
        if (SystemClock.uptimeMillis() < touched[p.id]) return mine[p.id];
        if (r != null && r.known[p.id]) return Math.max(p.min, Math.min(p.max, r.params[p.id]));
        return p.min;
    }

    private void paint(Row row, int v) {
        row.value.setText(row.p.show(v));
        if (row.bar != null) row.bar.setProgress(v);
        if (row.choices != null) {
            for (int i = 0; i < row.choices.getChildCount(); i++) {
                TextView o = (TextView) row.choices.getChildAt(i);
                boolean on = row.p.min + i == v;
                o.setTextColor(on ? 0xFF111111 : Ui.TEXT);
                o.setBackground(on ? Ui.round(Ui.ACCENT, 0, 12, getContext()) : Ui.round(0, 0xFF3C3C3C, 12, getContext()));
            }
        }
    }

    /** A new state: values follow the pedal; another preset or another model closes or rebuilds */
    void update(Rig r) {
        if (!open() || r == null) return;
        last = r;
        if (r.slot != slot) {
            close();
            return;
        }
        if (block != null) {
            Rig.Block now = null;
            for (Rig.Block b : r.blocks) if (b.id == block.id) now = b;
            if (now == null) {
                close();
                return;
            }
            if (now.on != block.on) { block.on = now.on; showOnOff(); }
            block.model = now.model;
        }
        if (kind != null && kind.model >= 0 && SystemClock.uptimeMillis() >= touched[kind.model]
                && kind.current(r) != shown) {
            build(r);
            return;
        }
        for (Row row : rows)
            if (SystemClock.uptimeMillis() >= touched[row.p.id] && r.known[row.p.id]
                    && (row.bar == null || !row.bar.isPressed()))
                paint(row, value(row.p, r));
    }

    /** For tests: the state of the editor as text */
    String describe() {
        StringBuilder s = new StringBuilder(title.getText()).append(" | ");
        if (block != null) s.append(block.on ? "on" : "off").append(" | ");
        if (shown != null) s.append(shown.name).append(" | ");
        for (Row row : rows) s.append(row.p.name).append('=').append(row.value.getText()).append("; ");
        return s.toString();
    }
}
