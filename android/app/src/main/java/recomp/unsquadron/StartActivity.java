package recomp.unsquadron;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.os.Bundle;
import android.view.Gravity;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.io.InputStream;

/** The first screen: choose the ROM once, then play. Works by touch and with a controller. */
public final class StartActivity extends Activity {
    private static final int PICK = 1;
    private static final int RED = Color.rgb(0xC6, 0, 0), PANEL = Color.rgb(0x29, 0x29, 0x39);
    private static final int YELLOW = Color.rgb(0xF7, 0xF7, 0x52), GREY = Color.rgb(0xB5, 0xB5, 0xC6);

    private TextView message;
    private LinearLayout buttons;
    private boolean reading;

    static File rom(Activity a) { return new File(a.getFilesDir(), Rom.FILE); }

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout page = new LinearLayout(this);
        page.setOrientation(LinearLayout.VERTICAL);
        page.setGravity(Gravity.CENTER);
        page.setPadding(dp(24), dp(16), dp(24), dp(16));

        TextView title = new TextView(this);
        title.setText("U.N. SQUADRON ReComp");
        title.setTextSize(26);
        title.setTextColor(Color.WHITE);
        title.setGravity(Gravity.CENTER);
        page.addView(title);

        message = new TextView(this);
        message.setTextSize(15);
        message.setTextColor(GREY);
        message.setGravity(Gravity.CENTER);
        message.setPadding(0, dp(10), 0, dp(14));
        page.addView(message);

        buttons = new LinearLayout(this);
        buttons.setOrientation(LinearLayout.VERTICAL);
        buttons.setGravity(Gravity.CENTER_HORIZONTAL);
        page.addView(buttons);

        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(Color.BLACK);
        scroll.addView(page);
        setContentView(scroll);
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (!reading) show(null);
    }

    private void show(String note) {
        buttons.removeAllViews();
        boolean ready = rom(this).length() == Rom.SIZE;
        boolean paused = ready && GameActivity.resumeFile(this).isFile();
        if (note != null) message.setText(note);
        else if (ready) message.setText("Settings in the game: Select + L3, or hold Select + Start for a second, or touch MENU.\nControls, Controller changes every button.");
        else message.setText("The game itself is not included. Choose your own ROM file:\nU.N. Squadron (USA), .sfc, .smc or .zip");
        if (paused) add("CONTINUE WHERE YOU LEFT OFF", true, this::play);
        if (ready) add(paused ? "START FROM THE BEGINNING" : "PLAY", !paused, () -> {
            GameActivity.resumeFile(this).delete();
            play();
        });
        add(ready ? "CHOOSE ANOTHER ROM FILE" : "CHOOSE THE ROM FILE", !ready, this::pick);
        add("ABOUT AND LICENCES", false, this::about);
        buttons.getChildAt(0).requestFocus();
    }

    private void play() { startActivity(new Intent(this, GameActivity.class)); }

    private void pick() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*");
        try {
            startActivityForResult(i, PICK);
        } catch (ActivityNotFoundException e) {
            show("This device has no file window to choose a file with.");
        }
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PICK || result != RESULT_OK || data == null || data.getData() == null) return;
        reading = true;
        buttons.removeAllViews();
        message.setText("Checking the file...");
        new Thread(() -> {
            String note;
            try (InputStream in = getContentResolver().openInputStream(data.getData())) {
                byte[] rom = in == null ? null : Rom.find(in);
                if (rom == null) {
                    note = "That is not U.N. Squadron (USA), or the file is damaged. Nothing was changed.";
                } else {
                    Rom.store(rom, rom(this));
                    note = "The ROM is right. Ready to play.";
                }
            } catch (IOException | RuntimeException e) {
                note = "The file could not be read. Nothing was changed.";
            }
            final String text = note;
            runOnUiThread(() -> {
                reading = false;
                if (!isDestroyed()) show(text);
            });
        }, "rom-check").start();
    }

    private void about() {
        StringBuilder text = new StringBuilder();
        try {
            text.append(asset("about.txt"));
            String[] names = getAssets().list("licenses");
            if (names != null) for (String n : names) text.append("\n\n==== ").append(n).append(" ====\n\n").append(asset("licenses/" + n));
        } catch (IOException e) {
            text.append("The licence texts could not be read.");
        }
        TextView view = new TextView(this);
        view.setText(text);
        view.setTextSize(13);
        view.setTextIsSelectable(false);
        view.setPadding(dp(18), dp(12), dp(18), dp(12));
        ScrollView scroll = new ScrollView(this);
        scroll.addView(view);
        new AlertDialog.Builder(this).setView(scroll).setPositiveButton("Close", null).show();
    }

    private String asset(String name) throws IOException {
        try (InputStream in = getAssets().open(name)) {
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] b = new byte[8192];
            for (int n; (n = in.read(b)) > 0; ) out.write(b, 0, n);
            return out.toString("UTF-8");
        }
    }

    private void add(String label, boolean main, Runnable action) {
        Button b = new Button(this);
        b.setText(label);
        b.setTextColor(Color.WHITE);
        b.setAllCaps(false);
        StateListDrawable look = new StateListDrawable();
        look.addState(new int[] { android.R.attr.state_pressed }, box(YELLOW, YELLOW));
        look.addState(new int[] { android.R.attr.state_focused }, box(main ? RED : PANEL, YELLOW));
        look.addState(new int[0], box(main ? RED : PANEL, main ? RED : PANEL));
        b.setBackground(look);
        b.setOnClickListener(v -> action.run());
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(dp(330), dp(48));
        p.setMargins(0, dp(4), 0, dp(4));
        buttons.addView(b, p);
    }

    private GradientDrawable box(int fill, int edge) {
        GradientDrawable d = new GradientDrawable();
        d.setColor(fill);
        d.setStroke(dp(3), edge);
        d.setCornerRadius(dp(6));
        return d;
    }

    private int dp(int v) { return Math.round(v * getResources().getDisplayMetrics().density); }
}
