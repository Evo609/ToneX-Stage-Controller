package io.github.tonexstage;

import android.animation.ValueAnimator;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.LinearGradient;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Shader;
import android.os.SystemClock;
import android.text.Layout;
import android.text.StaticLayout;
import android.text.TextPaint;
import android.view.HapticFeedbackConstants;
import android.view.MotionEvent;
import android.view.View;
import android.view.animation.DecelerateInterpolator;
import android.view.animation.OvershootInterpolator;

import java.io.InputStream;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

/** The Stage of the 4.3B, drawn: the number, the name, the amp, the tone bars and the effects. */
final class StageView extends View {
    interface Actions {
        void step(int direction);
        void toggle(Rig.Block block);
        void param(int id, int value);
        /** A tap on a tone bar: the big slider with minus and plus (value 0 to 127) */
        void adjust(int id, String name, int value);
        void ampPicture();
        /** Held: the settings of a block; null for the picture of the amp */
        void edit(Rig.Block block);
    }

    private static final int[] BARS = { Rig.GAIN, Rig.BASS, Rig.MID, Rig.TREBLE, Rig.VOLUME };
    private static final String[] BAR_NAMES = { "Gain", "Bass", "Mid", "Treble", "Volume" };

    private final Actions actions;
    private final float d;
    private final TextPaint number = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final TextPaint name = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final TextPaint small = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final TextPaint value = new TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint stroke = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint image = new Paint(Paint.FILTER_BITMAP_FLAG | Paint.ANTI_ALIAS_FLAG);
    private final Map<String, Bitmap> pictures = new HashMap<>();
    private Bitmap amp;
    private int ampIndex = -1;

    private Rig rig;
    private int shownSlot = -1;
    private float slide;            // the number and the name come in from the side of the change
    private float flash;            // 1 when the number lights up, back to 0
    private final ValueAnimator slider = ValueAnimator.ofFloat(1, 0);
    private final ValueAnimator flasher = ValueAnimator.ofFloat(1, 0);
    private int slideFrom;
    private boolean vibrate = true;
    private final int[] dragValue = new int[128];
    private long dragUntil;

    // where things are, worked out for the size and the orientation
    private final RectF numberBox = new RectF(), nameBox = new RectF(), ampBox = new RectF();
    private final RectF prevBox = new RectF(), nextBox = new RectF();
    private final RectF[] barBox = new RectF[5];
    private final RectF[] tileBox = new RectF[8];
    private int tiles = 8;          // the blocks of the chain the controller sends (7 without the EQ)
    private int viewW, viewH;
    private float numberSize, nameSize, subtitleY, tempoY, textX;
    private boolean landscape;

    // touch
    private float downX, downY;
    private int dragging = -1;
    private boolean swiping;
    private long lastSend;

    StageView(Context c, Actions a) {
        super(c);
        actions = a;
        d = getResources().getDisplayMetrics().density;
        number.setTypeface(Ui.bold);
        number.setColor(Ui.ACCENT);
        name.setTypeface(Ui.bold);
        name.setColor(Ui.TEXT);
        small.setTypeface(Ui.medium);
        small.setColor(Ui.MUTED);
        value.setTypeface(Ui.bold);
        value.setColor(Ui.TEXT);
        value.setTextAlign(Paint.Align.CENTER);
        stroke.setStyle(Paint.Style.STROKE);
        for (int i = 0; i < 5; i++) barBox[i] = new RectF();
        for (int i = 0; i < 8; i++) tileBox[i] = new RectF();
        slider.setDuration(190);
        slider.setInterpolator(new OvershootInterpolator(1.4f));
        slider.addUpdateListener(v -> { slide = (float) v.getAnimatedValue(); invalidate(); });
        flasher.setDuration(420);
        flasher.setInterpolator(new DecelerateInterpolator());
        flasher.addUpdateListener(v -> { flash = (float) v.getAnimatedValue(); invalidate(); });
        setHapticFeedbackEnabled(true);
    }

    void setVibrate(boolean on) {
        vibrate = on;
    }

    void show(Rig r) {
        if (r != null && r.ready && shownSlot >= 0 && r.slot != shownSlot) {
            int n = r.presetCount();
            int steps = ((r.slot - shownSlot) % n + n) % n;
            slideFrom = steps <= n / 2 ? 1 : -1;
            slider.start();
            flasher.start();
            if (vibrate)
                performHapticFeedback(HapticFeedbackConstants.CONFIRM);
        }
        if (r != null && r.ready)
            shownSlot = r.slot;
        int n = r != null && r.ready && !r.blocks.isEmpty() ? Math.min(8, r.blocks.size()) : 8;
        if (n != tiles) {
            tiles = n;
            if (viewW > 0) onSizeChanged(viewW, viewH, viewW, viewH);
        }
        rig = r;
        invalidate();
    }

    private Bitmap picture(String path) {
        Bitmap b = pictures.get(path);
        if (b == null && !pictures.containsKey(path)) {
            try (InputStream in = getContext().getAssets().open(path)) {
                b = BitmapFactory.decodeStream(in);
            } catch (Exception e) {
                b = null;
            }
            pictures.put(path, b);
        }
        return b;
    }

    private Bitmap ampPicture(int index) {
        if (index != ampIndex) {
            ampIndex = index;
            amp = null;
            if (index >= 0 && index < 28) {
                try (InputStream in = getContext().getAssets().open("amps/" + index + ".webp")) {
                    amp = BitmapFactory.decodeStream(in);
                } catch (Exception ignored) {
                }
            }
        }
        return amp;
    }

    @Override
    protected void onSizeChanged(int w, int h, int ow, int oh) {
        viewW = w;
        viewH = h;
        landscape = w > h;
        float pad = 16 * d;
        if (landscape) {
            // the 4.3B, scaled: number and name left, amp right, one row of bars, one row of effects
            float s = Math.min(w / 800f, h / 424f);
            float ox = (w - 800 * s) / 2, oy = (h - 424 * s) / 2;
            numberSize = 150 * s;
            nameSize = 34 * s;
            numberBox.set(ox + 54 * s, oy, ox + 250 * s, oy + 175 * s);
            textX = ox + 262 * s;
            nameBox.set(textX, oy + 20 * s, ox + 470 * s, oy + 104 * s);
            subtitleY = oy + 124 * s;
            tempoY = oy + 148 * s;
            ampBox.set(ox + 480 * s, oy + 14 * s, ox + 760 * s, oy + 160 * s);
            prevBox.set(ox, oy + 50 * s, ox + 48 * s, oy + 120 * s);
            nextBox.set(ox + 760 * s, oy + 50 * s, ox + 800 * s, oy + 120 * s);
            ampBox.right = ox + 750 * s;
            for (int i = 0; i < 5; i++)
                barBox[i].set(ox + (20 + i * 152) * s, oy + 196 * s, ox + (164 + i * 152) * s, oy + 230 * s);
            float tw = 86 * s, gap = tiles > 1 ? (800 * s - 28 * s - tiles * tw) / (tiles - 1) : 0;
            for (int i = 0; i < tiles; i++) {
                float x = ox + 14 * s + i * (tw + gap);
                tileBox[i].set(x, oy + 280 * s, x + tw, oy + 280 * s + 100 * s);
            }
        } else {
            float x = pad;
            numberSize = Math.min(w * 0.30f, 120 * d);
            nameSize = Math.min(w * 0.072f, 28 * d);
            number.setTextSize(numberSize);
            float numberWidth = number.measureText("04");
            float top = 8 * d;
            numberBox.set(x, top, x + numberWidth, top + numberSize * 0.95f);
            textX = numberBox.right + 12 * d;
            nameBox.set(textX, top + numberSize * 0.12f, w - pad, top + numberSize * 0.12f + nameSize * 2.3f);
            subtitleY = nameBox.bottom + 14 * d;
            tempoY = subtitleY + 18 * d;
            float ampTop = Math.max(numberBox.bottom, tempoY) + 14 * d;
            float ampHeight = Math.min(w * 0.34f, 140 * d);
            ampBox.set(pad + 44 * d, ampTop, w - pad - 44 * d, ampTop + ampHeight);
            prevBox.set(0, ampTop, pad + 40 * d, ampTop + ampHeight);
            nextBox.set(w - pad - 40 * d, ampTop, w, ampTop + ampHeight);
            float by = ampBox.bottom + 18 * d, bw = (w - 2 * pad - 4 * 8 * d) / 5;
            for (int i = 0; i < 5; i++)
                barBox[i].set(pad + i * (bw + 8 * d), by, pad + i * (bw + 8 * d) + bw, by + 34 * d);
            float ty = by + 34 * d + 30 * d;
            float tw = (w - 2 * pad - 3 * 10 * d) / 4;
            float th = Math.min(tw, (h - ty - 2 * 26 * d - 12 * d) / 2);
            for (int i = 0; i < tiles; i++) {
                float tx = pad + (i % 4) * (tw + 10 * d);
                float y = ty + (i / 4) * (th + 30 * d);
                tileBox[i].set(tx, y, tx + tw, y + th);
            }
        }
    }

    @Override
    protected void onDraw(Canvas c) {
        c.drawColor(Ui.BG);
        Rig r = rig;
        boolean ready = r != null && r.ready;

        // the number and the name, sliding in after a change
        float shift = slide * slideFrom * 28 * d;
        c.save();
        c.translate(shift, 0);
        number.setTextSize(numberSize);
        number.setLetterSpacing(-0.04f);
        number.setColor(blend(Ui.ACCENT, 0xFFFFB36B, flash));
        String num = ready ? r.label(r.slot) : "--";
        // "00A" is wider than two digits: smaller, to the width of the box
        float fit = number.measureText(num);
        if (fit > numberBox.width() * 1.02f) number.setTextSize(numberSize * numberBox.width() * 1.02f / fit);
        Paint.FontMetrics fm = number.getFontMetrics();
        Rect bounds = new Rect();
        number.getTextBounds("0", 0, 1, bounds);
        // the digits from the top of the name to the tempo line
        float base = landscape ? tempoY : numberBox.top - bounds.top;
        c.drawText(num, numberBox.left, base, number);
        name.setTextSize(nameSize);
        String presetName = ready ? r.presetName(r.slot) : Ui.t("Czekam na pedał…", "Waiting for the pedal…");
        drawName(c, presetName);
        c.restore();

        small.setTextSize((landscape ? 14 : 13) * d * (landscape ? Math.min(getWidth() / 800f / d * 1.4f, 1.2f) : 1));
        small.setColor(Ui.MUTED);
        if (ready) {
            String sub = r.banks
                    ? String.format(Locale.ROOT, "%s · %s / %s", r.pedalName(), r.label(r.slot), r.label(r.presetCount() - 1))
                    : String.format(Locale.ROOT, "%s · %d / %d", r.pedalName(), r.slot + 1, r.presetCount());
            c.drawText(sub, textX + shift * 0.5f, subtitleY, small);
            if (r.known[Rig.BPM]) {
                String t = r.bpm() + " BPM";
                c.drawText(t, textX, tempoY, small);
                int bpm = r.bpm();
                boolean lit = (SystemClock.uptimeMillis() % (60000 / bpm)) < 90;
                fill.setColor(lit ? Ui.ACCENT : Ui.LINE);
                c.drawCircle(textX + small.measureText(t) + 10 * d, tempoY - 5 * d, 5 * d, fill);
                postInvalidateDelayed(40);
            }
            if (r.known[Rig.BYPASS] && r.params[Rig.BYPASS] > 63) {
                fill.setColor(Ui.BAD);
                small.setColor(Ui.TEXT);
                float bx = textX + small.measureText(sub) + 12 * d;
                c.drawRoundRect(bx, subtitleY - 14 * d, bx + 70 * d, subtitleY + 4 * d, 4 * d, 4 * d, fill);
                c.drawText("BYPASS", bx + 8 * d, subtitleY, small);
            }
        }

        // the amp, without a frame
        Bitmap a = ready ? ampPicture(r.skin(r.slot)) : null;
        if (a != null) {
            float scale = Math.min(ampBox.width() / a.getWidth(), ampBox.height() / a.getHeight());
            float w = a.getWidth() * scale, h = a.getHeight() * scale;
            RectF to = new RectF(ampBox.centerX() - w / 2, ampBox.centerY() - h / 2, ampBox.centerX() + w / 2, ampBox.centerY() + h / 2);
            c.drawBitmap(a, null, to, image);
        } else if (ready) {
            small.setColor(Ui.OFF);
            small.setTextAlign(Paint.Align.CENTER);
            c.drawText(Ui.t("Przytrzymaj, aby wybrać wzmacniacz", "Hold to choose the amp"), ampBox.centerX(), ampBox.centerY(), small);
            small.setTextAlign(Paint.Align.LEFT);
        }

        // arrows: the previous and the next preset
        drawArrow(c, prevBox, -1, ready);
        drawArrow(c, nextBox, 1, ready);

        // the tone values
        value.setTextSize((landscape ? barBox[0].height() * 0.6f : 17 * d));
        for (int i = 0; i < 5; i++) {
            RectF b = barBox[i];
            int id = BARS[i];
            boolean known = ready && r.known[id];
            int v = SystemClock.uptimeMillis() < dragUntil && dragValue[id] >= 0 ? dragValue[id] : (known ? r.params[id] : 0);
            fill.setColor(0xFF2A2622);
            c.drawRect(b, fill);
            if (known) {
                fill.setColor(i == 4 ? 0xFFB5562A : Ui.ACCENT);
                c.drawRect(b.left, b.top, b.left + b.width() * v / 127f, b.bottom, fill);
                // 0.0-10.0 as the pedal shows it (its own number, and v * 10 / 127 while a finger moves the bar);
                // 0-100 with a firmware that sends no numbers
                boolean moving = SystemClock.uptimeMillis() < dragUntil && dragValue[id] >= 0;
                c.drawText(r.knobShown(id, v, moving), b.centerX(), b.centerY() + value.getTextSize() * 0.36f, value);
            }
            if (dragging == i) {
                stroke.setColor(Ui.TEXT);
                stroke.setStrokeWidth(2 * d);
                c.drawRect(b, stroke);
            }
            small.setColor(dragging == i ? Ui.TEXT : Ui.MUTED);
            small.setTextAlign(Paint.Align.CENTER);
            c.drawText(BAR_NAMES[i], b.centerX(), b.bottom + 16 * d, small);
            small.setTextAlign(Paint.Align.LEFT);
        }

        // the effects in the order of the signal, the model under each
        for (int i = 0; i < tiles; i++) {
            Rig.Block blk = ready && i < r.blocks.size() ? r.blocks.get(i) : null;
            drawTile(c, tileBox[i], blk);
        }
        if (locked && ready) {
            TextPaint lp = new TextPaint(small);
            lp.setTextSize(13 * d);
            lp.setColor(Ui.ACCENT);
            lp.setTextAlign(Paint.Align.CENTER);
            lp.setFakeBoldText(true);
            float y = Math.min(getHeight() - 10 * d, tileBox[Math.max(0, tiles - 1)].bottom + 46 * d);
            c.drawText(Ui.t("ZABLOKOWANE · przytrzymaj numer, by odblokować", "LOCKED · hold the number to unlock"),
                    getWidth() / 2f, y, lp);
        }
    }

    private void drawName(Canvas c, String text) {
        float w = nameBox.width();
        float size = nameSize;
        StaticLayout l;
        do {
            name.setTextSize(size);
            l = StaticLayout.Builder.obtain(text, 0, text.length(), name, (int) w).setMaxLines(2)
                    .setEllipsize(android.text.TextUtils.TruncateAt.END).setLineSpacing(0, 0.95f).build();
            size *= 0.9f;
        } while ((l.getLineCount() > 2 || longestWordTooWide(text, w)) && size > nameSize * 0.55f);
        c.save();
        c.translate(nameBox.left, nameBox.top);
        l.draw(c);
        c.restore();
    }

    private boolean longestWordTooWide(String text, float w) {
        for (String word : text.split(" "))
            if (name.measureText(word) > w) return true;
        return false;
    }

    private void drawArrow(Canvas c, RectF box, int direction, boolean ready) {
        if (!ready) return;
        float cx = box.centerX(), cy = box.centerY(), r = Math.min(box.width(), 44 * d) / 2 - 2 * d;
        fill.setColor(0xFF1B1916);
        c.drawCircle(cx, cy, r, fill);
        stroke.setColor(0xFF3C3C3C);
        stroke.setStrokeWidth(1.5f * d);
        c.drawCircle(cx, cy, r, stroke);
        Path p = new Path();
        float s = r * 0.42f;
        p.moveTo(cx + direction * s, cy);
        p.lineTo(cx - direction * s * 0.7f, cy - s);
        p.lineTo(cx - direction * s * 0.7f, cy + s);
        p.close();
        fill.setColor(Ui.ACCENT);
        c.drawPath(p, fill);
    }

    private void drawTile(Canvas c, RectF b, Rig.Block blk) {
        boolean on = blk != null && blk.on;
        int color = blk != null ? Ui.effectColor(blk.category) : Ui.LINE;
        fill.setColor(0xFF1B1916);
        c.drawRoundRect(b, 9 * d, 9 * d, fill);
        stroke.setStrokeWidth(2 * d);
        stroke.setColor(on ? color : 0xFF2A2622);
        c.drawRoundRect(b, 9 * d, 9 * d, stroke);
        if (blk == null) return;
        RectF inner = new RectF(b.left + 8 * d, b.top + 8 * d, b.right - 8 * d, b.bottom - 8 * d);
        image.setAlpha(on ? 255 : 100);
        if (blk.category == 33) {
            drawCab(c, inner, on);
        } else {
            Bitmap p = null;
            switch (blk.category) {
                case 1: p = picture("pedals/gate.webp"); break;
                case 2: p = picture("pedals/comp.webp"); break;
                case 4: p = picture("pedals/eq.webp"); break;
                case 6: p = picture("pedals/mod.webp"); break;
                case 9: p = picture("pedals/delay.webp"); break;
                case 10: p = picture("pedals/reverb.webp"); break;
                case 32: p = rig != null ? ampPicture(rig.skin(rig.slot)) : null; break;
                default: break;
            }
            if (p != null) {
                float s = Math.min(inner.width() / p.getWidth(), inner.height() / p.getHeight());
                float w = p.getWidth() * s, h = p.getHeight() * s;
                c.drawBitmap(p, null, new RectF(inner.centerX() - w / 2, inner.centerY() - h / 2, inner.centerX() + w / 2,
                        inner.centerY() + h / 2), image);
            }
        }
        image.setAlpha(255);
        small.setTextAlign(Paint.Align.CENTER);
        small.setColor(on ? Ui.TEXT : Ui.OFF);
        small.setTypeface(Ui.bold);
        String label = Rig.shortModel(blk);
        float max = b.width() + 8 * d;
        float size = small.getTextSize();
        while (small.measureText(label) > max && small.getTextSize() > 8 * d)
            small.setTextSize(small.getTextSize() * 0.92f);
        c.drawText(label, b.centerX(), b.bottom + 18 * d, small);
        small.setTextSize(size);
        small.setTypeface(Ui.medium);
        small.setTextAlign(Paint.Align.LEFT);
    }

    /** A 2x12 cabinet, as on the controller */
    private void drawCab(Canvas c, RectF box, boolean on) {
        float h = box.height(), w = Math.min(box.width(), h * 0.75f);
        RectF cab = new RectF(box.centerX() - w / 2, box.top, box.centerX() + w / 2, box.bottom);
        fill.setShader(null);
        fill.setColor(on ? 0xFF1A1714 : 0xFF0E0C0B);
        c.drawRoundRect(cab, 4 * d, 4 * d, fill);
        stroke.setStrokeWidth(2 * d);
        stroke.setColor(on ? 0xFF6B6259 : 0xFF2E2A26);
        c.drawRoundRect(cab, 4 * d, 4 * d, stroke);
        fill.setColor(on ? 0xFFB8AFA4 : 0xFF3A3530);
        c.drawRoundRect(cab.centerX() - w / 6, cab.top + h * 0.04f, cab.centerX() + w / 6, cab.top + h * 0.08f, 2 * d, 2 * d, fill);
        RectF cloth = new RectF(cab.left + w * 0.1f, cab.top + h * 0.13f, cab.right - w * 0.1f, cab.bottom - h * 0.08f);
        fill.setShader(new LinearGradient(0, cloth.top, 0, cloth.bottom, on ? 0xFF3B2A22 : 0xFF1A120E, on ? 0xFF241913 : 0xFF110B09,
                Shader.TileMode.CLAMP));
        c.drawRoundRect(cloth, 3 * d, 3 * d, fill);
        fill.setShader(null);
        float sp = Math.min(cloth.width() * 0.8f, cloth.height() / 2 * 0.85f) / 2;
        for (int i = 0; i < 2; i++) {
            float cy = cloth.top + cloth.height() * (i == 0 ? 0.25f : 0.75f);
            fill.setColor(0xFF17120F);
            c.drawCircle(cloth.centerX(), cy, sp, fill);
            stroke.setColor(0xFF5A4A40);
            c.drawCircle(cloth.centerX(), cy, sp, stroke);
            fill.setColor(0xFF2C2420);
            c.drawCircle(cloth.centerX(), cy, sp / 3, fill);
        }
    }

    private static int blend(int a, int b, float t) {
        return Color.rgb((int) (Color.red(a) + (Color.red(b) - Color.red(a)) * t),
                (int) (Color.green(a) + (Color.green(b) - Color.green(a)) * t),
                (int) (Color.blue(a) + (Color.blue(b) - Color.blue(a)) * t));
    }

    private int barAt(float x, float y) {
        for (int i = 0; i < 5; i++) {
            RectF b = barBox[i];
            if (x >= b.left - 4 * d && x <= b.right + 4 * d && y >= b.top - 10 * d && y <= b.bottom + 20 * d) return i;
        }
        return -1;
    }

    private int tileAt(float x, float y) {
        for (int i = 0; i < tiles; i++) {
            RectF b = tileBox[i];
            if (b.contains(x, y) || (x >= b.left && x <= b.right && y >= b.bottom && y <= b.bottom + 24 * d)) return i;
        }
        return -1;
    }

    private void dragTo(int bar, float x) {
        RectF b = barBox[bar];
        int v = Math.max(0, Math.min(127, Math.round((x - b.left) / b.width() * 127)));
        int id = BARS[bar];
        dragValue[id] = v;
        dragUntil = SystemClock.uptimeMillis() + 1500;
        long now = SystemClock.uptimeMillis();
        if (now - lastSend > 70) {
            lastSend = now;
            actions.param(id, v);
        }
        invalidate();
    }

    private boolean barMoved;   // the finger moved on a bar: a drag, not a tap

    /** The value shown on a bar while it is being set from the big slider. */
    void hold(int id, int v) {
        dragValue[id] = v;
        dragUntil = SystemClock.uptimeMillis() + 1500;
        invalidate();
    }

    private boolean locked;     // taps and swipes ignored; the big number held toggles it
    private final Runnable lockToggle = () -> {
        locked = !locked;
        swiping = false;
        dragging = -2;
        performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        invalidate();
    };
    private final Runnable longPress = this::onLongPress;
    private Rig.Block held;     // the block of the tile held, null for the picture of the amp

    private void onLongPress() {
        swiping = false;
        dragging = -2;
        performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);
        actions.edit(held);
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        Rig r = rig;
        boolean ready = r != null && r.ready;
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                downX = e.getX();
                downY = e.getY();
                if (ready && numberBox.contains(downX, downY))
                    postDelayed(lockToggle, 700);
                if (locked) {
                    dragging = -1;
                    swiping = false;
                    return true;
                }
                dragging = ready ? barAt(downX, downY) : -1;
                swiping = dragging < 0;
                barMoved = false;
                if (dragging >= 0) {
                    getParent().requestDisallowInterceptTouchEvent(true);
                } else if (ready && ampBox.contains(downX, downY)) {
                    held = null;
                    postDelayed(longPress, 500);
                } else if (ready) {
                    int t = tileAt(downX, downY);
                    if (t >= 0 && t < r.blocks.size()) {
                        held = r.blocks.get(t);
                        postDelayed(longPress, 500);
                    }
                }
                return true;
            case MotionEvent.ACTION_MOVE:
                if (Math.abs(e.getX() - downX) > 12 * d || Math.abs(e.getY() - downY) > 12 * d) {
                    removeCallbacks(longPress);
                    removeCallbacks(lockToggle);
                }
                if (dragging >= 0) {
                    if (!barMoved && Math.abs(e.getX() - downX) > 12 * d) barMoved = true;
                    if (barMoved) dragTo(dragging, e.getX());
                }
                return true;
            case MotionEvent.ACTION_UP:
                removeCallbacks(longPress);
                removeCallbacks(lockToggle);
                if (locked) {
                    dragging = -1;
                    return true;
                }
                float dx = e.getX() - downX, dy = e.getY() - downY;
                if (dragging >= 0) {
                    int id = BARS[dragging];
                    if (barMoved) {
                        actions.param(id, dragValue[id]);
                    } else {
                        // a tap: the big slider of this value
                        int raw = SystemClock.uptimeMillis() < dragUntil ? dragValue[id] : (ready && r.known[id] ? r.params[id] : 0);
                        actions.adjust(id, BAR_NAMES[dragging], raw);
                    }
                    barMoved = false;
                    dragging = -1;
                    invalidate();
                    return true;
                }
                if (dragging == -2) {
                    dragging = -1;
                    return true;
                }
                if (!ready) return true;
                // a swipe left or right changes the preset, as on the controller
                if (swiping && Math.abs(dx) > 60 * d && Math.abs(dy) < Math.abs(dx) * 0.6f) {
                    actions.step(dx < 0 ? 1 : -1);
                    return true;
                }
                if (Math.abs(dx) < 12 * d && Math.abs(dy) < 12 * d) {
                    if (prevBox.contains(downX, downY)) { actions.step(-1); return true; }
                    if (nextBox.contains(downX, downY)) { actions.step(1); return true; }
                    int t = tileAt(downX, downY);
                    if (t >= 0 && t < r.blocks.size()) {
                        Rig.Block b = r.blocks.get(t);
                        b.on = !b.on;
                        if (vibrate) performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP);
                        actions.toggle(b);
                        invalidate();
                    }
                }
                return true;
            case MotionEvent.ACTION_CANCEL:
                removeCallbacks(longPress);
                removeCallbacks(lockToggle);
                dragging = -1;
                invalidate();
                return true;
            default:
                return true;
        }
    }
}
