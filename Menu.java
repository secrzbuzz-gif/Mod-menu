package com.plsmod;

import android.app.Activity;
import android.graphics.Color;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.CompoundButton;
import android.widget.FrameLayout;
import android.widget.LinearLayout;

public class Menu {
    static boolean loaded = false;
    static boolean shown = false;

    static {
        try { System.loadLibrary("plsmod"); loaded = true; } catch (Throwable t) { loaded = false; }
    }

    static native void nSetSpeed(float v);
    static native void nSetStamina(boolean on);
    static native void nSetFreeze(boolean on);

    public static void show(final Activity a) {
        if (shown) return;
        shown = true;
        a.runOnUiThread(new Runnable() {
            public void run() {
                try { build(a); } catch (Throwable t) { }
            }
        });
    }

    static void build(final Activity a) {
        final float[] speeds = {1f, 1.25f, 1.5f, 2f, 3f};
        final int[] idx = {0};

        LinearLayout root = new LinearLayout(a);
        root.setOrientation(LinearLayout.VERTICAL);

        final LinearLayout panel = new LinearLayout(a);
        panel.setOrientation(LinearLayout.VERTICAL);
        panel.setBackgroundColor(Color.argb(210, 20, 20, 20));
        panel.setPadding(24, 24, 24, 24);
        panel.setVisibility(View.GONE);

        Button toggle = new Button(a);
        toggle.setText("MOD");
        toggle.setAlpha(0.8f);
        toggle.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                panel.setVisibility(panel.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
            }
        });

        CheckBox stam = new CheckBox(a);
        stam.setText("Unlimited stamina");
        stam.setTextColor(Color.WHITE);
        stam.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            public void onCheckedChanged(CompoundButton b, boolean c) { if (loaded) nSetStamina(c); }
        });

        CheckBox frz = new CheckBox(a);
        frz.setText("Freeze timer");
        frz.setTextColor(Color.WHITE);
        frz.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            public void onCheckedChanged(CompoundButton b, boolean c) { if (loaded) nSetFreeze(c); }
        });

        final Button spd = new Button(a);
        spd.setText("Speed: x1");
        spd.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                idx[0] = (idx[0] + 1) % speeds.length;
                float s = speeds[idx[0]];
                spd.setText("Speed: x" + s);
                if (loaded) nSetSpeed(s);
            }
        });

        panel.addView(spd);
        panel.addView(stam);
        panel.addView(frz);
        root.addView(toggle);
        root.addView(panel);

        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT,
                Gravity.TOP | Gravity.START);
        lp.topMargin = 80;
        a.addContentView(root, lp);
    }
}
