package io.github.tonexstage;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Build;
import android.os.LocaleList;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.RippleDrawable;
import android.content.res.ColorStateList;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.Locale;

/** The look of the 4.3B: black, the orange of the controller, Montserrat. */
final class Ui {
    static final int BG = 0xFF000000;
    static final int PANEL = 0xFF141210;
    static final int LINE = 0xFF2A2622;
    static final int ACCENT = 0xFFE8743B;
    static final int TEXT = 0xFFFFFFFF;
    static final int MUTED = 0xFF8A847C;
    static final int OFF = 0xFF6A645C;
    static final int GOOD = 0xFF3CCF6E;
    static final int BAD = 0xFFFF5A4A;

    static Typeface bold;
    static Typeface medium;
    static boolean polish;

    private Ui() {}

    static void init(Context c) {
        if (bold == null) {
            bold = Typeface.createFromAsset(c.getAssets(), "fonts/bold.ttf");
            medium = Typeface.createFromAsset(c.getAssets(), "fonts/medium.ttf");
        }
        polish = resolve(c);
    }

    // The language of the app: 0 as the phone, 1 Polish, 2 English. On Android 13+ it is the per-app language of
    // the system (also set in Settings > Apps), below that a setting of the app.
    static final int AUTO = 0, POLISH = 1, ENGLISH = 2;

    private static SharedPreferences prefs(Context c) {
        return c.getSharedPreferences("stage", Context.MODE_PRIVATE);
    }

    static int language(Context c) {
        if (Build.VERSION.SDK_INT >= 33) {
            android.app.LocaleManager lm = c.getSystemService(android.app.LocaleManager.class);
            LocaleList l = lm != null ? lm.getApplicationLocales() : LocaleList.getEmptyLocaleList();
            if (l.isEmpty()) return AUTO;
            return "pl".equals(l.get(0).getLanguage()) ? POLISH : ENGLISH;
        }
        return prefs(c).getInt("lang", AUTO);
    }

    static void setLanguage(Context c, int choice) {
        prefs(c).edit().putInt("lang", choice).apply();
        if (Build.VERSION.SDK_INT >= 33) {
            android.app.LocaleManager lm = c.getSystemService(android.app.LocaleManager.class);
            if (lm != null)
                lm.setApplicationLocales(choice == AUTO ? LocaleList.getEmptyLocaleList()
                        : LocaleList.forLanguageTags(choice == POLISH ? "pl" : "en"));
        }
        polish = resolve(c);
    }

    /** Polish or not, from the choice; for "as the phone" the language of the phone */
    static boolean resolve(Context c) {
        int choice = language(c);
        if (choice != AUTO) return choice == POLISH;
        Locale phone;
        if (Build.VERSION.SDK_INT >= 33) {
            android.app.LocaleManager lm = c.getSystemService(android.app.LocaleManager.class);
            LocaleList l = lm != null ? lm.getSystemLocales() : LocaleList.getDefault();
            phone = l.isEmpty() ? Locale.getDefault() : l.get(0);
        } else {
            LocaleList l = android.content.res.Resources.getSystem().getConfiguration().getLocales();
            phone = l.isEmpty() ? Locale.getDefault() : l.get(0);
        }
        return "pl".equals(phone.getLanguage());
    }

    /** Polish on a Polish phone, English elsewhere. */
    static String t(String pl, String en) {
        return polish ? pl : en;
    }

    static int dp(Context c, float v) {
        return Math.round(TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, v, c.getResources().getDisplayMetrics()));
    }

    static TextView text(Context c, String s, float sp, int color, boolean strong) {
        TextView v = new TextView(c);
        v.setText(s);
        v.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        v.setTextColor(color);
        v.setTypeface(strong ? bold : medium);
        v.setIncludeFontPadding(false);
        return v;
    }

    static GradientDrawable round(int fill, int stroke, float radius, Context c) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setCornerRadius(dp(c, radius));
        if (stroke != 0)
            d.setStroke(dp(c, 1.5f), stroke);
        return d;
    }

    static void pressable(View v, GradientDrawable shape) {
        v.setBackground(new RippleDrawable(ColorStateList.valueOf(0x40FFFFFF), shape, null));
        v.setClickable(true);
        v.setFocusable(true);
    }

    /** The orange button of the controller, or an outlined one. */
    static TextView button(Context c, String s, boolean main, View.OnClickListener click) {
        TextView v = text(c, s.toUpperCase(Locale.ROOT), 15, main ? 0xFF111111 : TEXT, true);
        v.setGravity(Gravity.CENTER);
        v.setLetterSpacing(0.06f);
        v.setMinHeight(dp(c, 52));
        v.setPadding(dp(c, 16), 0, dp(c, 16), 0);
        pressable(v, main ? round(ACCENT, 0, 14, c) : round(0x00000000, 0xFF3C3C3C, 12, c));
        v.setOnClickListener(click);
        return v;
    }

    static LinearLayout column(Context c) {
        LinearLayout l = new LinearLayout(c);
        l.setOrientation(LinearLayout.VERTICAL);
        return l;
    }

    static LinearLayout row(Context c) {
        LinearLayout l = new LinearLayout(c);
        l.setOrientation(LinearLayout.HORIZONTAL);
        l.setGravity(Gravity.CENTER_VERTICAL);
        return l;
    }

    static LinearLayout card(Context c) {
        LinearLayout l = column(c);
        l.setBackground(round(PANEL, LINE, 14, c));
        l.setPadding(dp(c, 16), dp(c, 12), dp(c, 16), dp(c, 12));
        return l;
    }

    static LinearLayout.LayoutParams wide(Context c, int top) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT);
        p.topMargin = dp(c, top);
        return p;
    }

    /** The small heading above a group, as on the controller. */
    static TextView label(Context c, String s) {
        TextView v = text(c, s.toUpperCase(Locale.ROOT), 12, MUTED, true);
        v.setLetterSpacing(0.15f);
        return v;
    }

    static int effectColor(int category) {
        switch (category) {
            case 1: return 0xFF9AA5B1;
            case 2: return 0xFF2EC4B6;
            case 4: return 0xFFC9B458;
            case 6: return 0xFFB46CFF;
            case 9: return 0xFF2FA8FF;
            case 10: return 0xFF5B7CFF;
            case 32: return ACCENT;
            case 33: return 0xFFC08A5B;
            default: return LINE;
        }
    }

    static int dim(int color) {
        return Color.argb(255, Color.red(color) / 3, Color.green(color) / 3, Color.blue(color) / 3);
    }
}
