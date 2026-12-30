package recomp.unsquadron;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.MotionEvent;
import android.view.View;

/** SNES buttons on the glass. Sizes follow the height of the screen, so the 4:3 picture stays free on wide phones. */
final class PadView extends View {
    interface Listener { void buttons(int bits); void menu(); }

    static final int B = 1, Y = 2, SELECT = 4, START = 8, UP = 16, DOWN = 32, LEFT = 64, RIGHT = 128,
        A = 256, X = 512, L = 1024, R = 2048;
    private static final int MENU = 1 << 16, STATES = 1 << 17;

    /** x from the left edge, or from the right edge when negative; all in parts of the height. */
    private static final class Key {
        final int bit; final String name; final float x, y, w, h;
        Key(int bit, String name, float x, float y, float w, float h) {
            this.bit = bit; this.name = name; this.x = x; this.y = y; this.w = w; this.h = h;
        }
    }
    private static final float PAD_X = 0.23f, PAD_Y = 0.60f, PAD_R = 0.20f;
    private static final Key[] KEYS = {
        new Key(X, "X", -0.23f, 0.47f, 0.13f, 0.13f), new Key(B, "B", -0.23f, 0.73f, 0.13f, 0.13f),
        new Key(Y, "Y", -0.36f, 0.60f, 0.13f, 0.13f), new Key(A, "A", -0.10f, 0.60f, 0.13f, 0.13f),
        new Key(L, "L", 0.18f, 0.10f, 0.28f, 0.11f), new Key(R, "R", -0.18f, 0.10f, 0.28f, 0.11f),
        new Key(MENU, "MENU", 0.13f, 0.27f, 0.20f, 0.08f), new Key(STATES, "SAVES", -0.13f, 0.27f, 0.20f, 0.08f),
        new Key(SELECT, "SELECT", 0.23f, 0.92f, 0.22f, 0.09f), new Key(START, "START", -0.23f, 0.92f, 0.22f, 0.09f),
    };

    private final Listener listener;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private int held;
    private boolean hidden;

    PadView(Context c, Listener l) {
        super(c);
        listener = l;
        setFocusable(false);
    }

    void hide() {
        if (hidden) return;
        hidden = true;
        release();
        invalidate();
    }

    void release() { set(0); }

    /** Which buttons a finger at x, y presses, on a screen of w by h. */
    static int hit(float x, float y, float w, float h) {
        int bits = 0;
        float dx = x / h - PAD_X, dy = y / h - PAD_Y, far = (float) Math.hypot(dx, dy);
        if (far > 0.045f && far < PAD_R * 1.35f) {
            // Eight equal directions of 45 degrees.
            if (Math.abs(dx) > far * 0.3827f) bits |= dx < 0 ? LEFT : RIGHT;
            if (Math.abs(dy) > far * 0.3827f) bits |= dy < 0 ? UP : DOWN;
            return bits;
        }
        for (Key k : KEYS) {
            float cx = k.x < 0 ? w / h + k.x : k.x;
            // A little larger than drawn, so that a finger between two of A B X Y presses both.
            if (Math.abs(x / h - cx) < k.w * 0.62f && Math.abs(y / h - k.y) < k.h * 0.62f) bits |= k.bit;
        }
        return bits;
    }

    @Override
    public boolean onTouchEvent(MotionEvent e) {
        int action = e.getActionMasked();
        if (hidden) {                       // the first touch only brings the buttons back
            if (action == MotionEvent.ACTION_DOWN) { hidden = false; invalidate(); }
            return action != MotionEvent.ACTION_DOWN;
        }
        int bits = 0;
        if (action != MotionEvent.ACTION_CANCEL && action != MotionEvent.ACTION_UP)
            for (int i = 0; i < e.getPointerCount(); i++)
                if (action != MotionEvent.ACTION_POINTER_UP || i != e.getActionIndex())
                    bits |= hit(e.getX(i), e.getY(i), getWidth(), getHeight());
        set(bits);
        return true;
    }

    private void set(int bits) {
        if (bits == held) return;
        int before = held;
        held = bits;
        // SAVES is the framework's own gesture for the save states: Select and R together.
        listener.buttons((bits & 0xfff) | ((bits & STATES) != 0 ? SELECT | R : 0));
        if ((bits & MENU) != 0 && (before & MENU) == 0) listener.menu();
        invalidate();
    }

    @Override
    protected void onDraw(Canvas c) {
        if (hidden) return;
        float w = getWidth(), h = getHeight();
        paint.setTextAlign(Paint.Align.CENTER);
        float arm = PAD_R * 0.36f;
        rect(c, PAD_X * h, PAD_Y * h, PAD_R * 2 * h, arm * 2 * h, 0.03f * h, (held & (LEFT | RIGHT)) != 0);
        rect(c, PAD_X * h, PAD_Y * h, arm * 2 * h, PAD_R * 2 * h, 0.03f * h, (held & (UP | DOWN)) != 0);
        for (Key k : KEYS) {
            float x = (k.x < 0 ? w / h + k.x : k.x) * h, y = k.y * h;
            rect(c, x, y, k.w * h, k.h * h, Math.min(k.w, k.h) * h / 2, (held & k.bit) != 0);
            paint.setStyle(Paint.Style.FILL);
            paint.setColor(Color.argb(190, 255, 255, 255));
            paint.setTextSize((k.name.length() == 1 ? 0.06f : 0.035f) * h);
            c.drawText(k.name, x, y - (paint.ascent() + paint.descent()) / 2, paint);
        }
    }

    private void rect(Canvas c, float x, float y, float w, float h, float round, boolean on) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(on ? Color.argb(130, 0xC6, 0, 0) : Color.argb(60, 160, 160, 180));
        c.drawRoundRect(x - w / 2, y - h / 2, x + w / 2, y + h / 2, round, round, paint);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(Math.max(2, getHeight() / 360f));
        paint.setColor(Color.argb(120, 255, 255, 255));
        c.drawRoundRect(x - w / 2, y - h / 2, x + w / 2, y + h / 2, round, round, paint);
    }
}
