package recomp.unsquadron;

import android.app.Activity;
import android.content.Context;
import android.os.Bundle;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowManager;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

/** The game: SDL's own activity with our touch buttons on top. */
public final class GameActivity extends SDLActivity {
    private PadView pad;

    static File resumeFile(Context c) { return new File(c.getFilesDir(), "saves/android_resume.sav"); }

    @Override
    protected void onCreate(Bundle state) {
        firstSettings();
        super.onCreate(state);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        if (SDLActivity.mBrokenLibraries || SDLActivity.mLayout == null) return;
        pad = new PadView(this, new PadView.Listener() {
            @Override public void buttons(int bits) { nativeButtons(bits); }
            @Override public void menu() { nativeMenu(); }
        });
        SDLActivity.mLayout.addView(pad);
    }

    /** The host's default is a window; a phone wants the whole screen. Only when there are no settings yet. */
    private void firstSettings() {
        new File(getFilesDir(), "saves").mkdirs();
        File ini = new File(getFilesDir(), "config.ini");
        if (ini.exists()) return;
        try (FileOutputStream out = new FileOutputStream(ini)) {
            out.write("[Graphics]\nFullscreen = 1\nOutputMethod = SDL\n".getBytes("US-ASCII"));
        } catch (IOException e) {
            ini.delete();
        }
    }

    @Override protected String[] getLibraries() { return new String[] { "main" }; }

    @Override
    protected String[] getArguments() {
        List<String> a = new ArrayList<>();
        a.add("--no-launcher");
        if (resumeFile(this).isFile()) {
            a.add("--resume-state");
            a.add(resumeFile(this).getPath());
        }
        a.add("--rom");
        a.add(new File(getFilesDir(), Rom.FILE).getPath());
        return a.toArray(new String[0]);
    }

    /** The manifest keeps the game in landscape; SDL would let it turn with the phone. */
    @Override public void setOrientationBis(int w, int h, boolean resizable, String hint) { }

    @Override
    public void onWindowFocusChanged(boolean focus) {
        super.onWindowFocusChanged(focus);
        if (focus) getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
            | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE
            | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        else if (pad != null) pad.release();
    }

    @Override public void onBackPressed() { if (pad != null) nativeMenu(); else super.onBackPressed(); }

    /** The touch buttons go away while a controller is in use and come back at a touch. */
    @Override
    public boolean dispatchKeyEvent(KeyEvent e) {
        if (pad != null && fromPad(e.getSource()) && KeyEvent.isGamepadButton(e.getKeyCode())) pad.hide();
        return super.dispatchKeyEvent(e);
    }

    @Override
    public boolean dispatchGenericMotionEvent(MotionEvent e) {
        if (pad != null && fromPad(e.getSource()) && (Math.abs(e.getAxisValue(MotionEvent.AXIS_X)) > 0.5f
            || Math.abs(e.getAxisValue(MotionEvent.AXIS_Y)) > 0.5f || e.getAxisValue(MotionEvent.AXIS_HAT_X) != 0
            || e.getAxisValue(MotionEvent.AXIS_HAT_Y) != 0)) pad.hide();
        return super.dispatchGenericMotionEvent(e);
    }

    private static boolean fromPad(int source) {
        return (source & InputDevice.SOURCE_GAMEPAD) == InputDevice.SOURCE_GAMEPAD
            || (source & InputDevice.SOURCE_JOYSTICK) == InputDevice.SOURCE_JOYSTICK;
    }

    @Override
    protected void onDestroy() {
        super.onDestroy();
        // Our own ":game" process only. SDL runs the C program once per process, so the next start needs a new one,
        // also when Android closed this screen by itself; the moment was saved when it went to the background.
        android.os.Process.killProcess(android.os.Process.myPid());
    }

    /** Buttons in the SNES order: B Y Select Start Up Down Left Right A X L R from bit 0. */
    private static native void nativeButtons(int bits);
    /** Opens the settings menu, or goes one page back in it. */
    private static native void nativeMenu();
}
