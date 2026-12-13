package com.ntrrecomp.engine;

/**
 * The fingers on the minimap (DsPad): a tap swaps the screens, a drag moves it, a second finger pinches its size. Plain
 * arithmetic in window pixels, no Android (MapTouchTest). The PC's is frontend/src/minimap.hpp (MapFingers), and what
 * they do to its place is the same: the size 0.5 to 2.5 times the default, the whole minimap kept on the screen.
 */
final class MapTouch {
    enum Lift { NONE, SWAP, SAVE }

    static final float MIN_SCALE = 0.5f, MAX_SCALE = 2.5f;
    private static final float DRAG_START = 0.02f;  // a press becomes a drag past this, in window heights
    private static final float NEAR = 0.25f;        // how far off it the second finger is still a pinch, in its size

    private static final int IDLE = 0, PRESS = 1, DRAG = 2, PINCH = 3;
    private int state = IDLE;
    private int first, second;                 // pointer ids (`second`: while pinching)
    private float x1, y1, x2, y2;              // where those fingers are
    private float downX, downY, fromX, fromY;  // the drag: where the finger and the centre were at its start
    private float fromDist, fromScale;         // the pinch: the fingers' distance and the scale at its start
    private float cx, cy, scale = 1f, w0, h0, w, h;

    /** A finger down on the minimap, whose centre is (cx, cy) and which is `scale` times its default size w0 x h0, in a
     *  window w x h. */
    void down(int id, float x, float y, float cx, float cy, float scale, float w0, float h0, float w, float h) {
        this.cx = cx;
        this.cy = cy;
        this.scale = scale;
        this.w0 = w0;
        this.h0 = h0;
        this.w = w;
        this.h = h;
        state = PRESS;
        dragFrom(id, x, y);
    }

    /** A second finger down: from here the two size the minimap about its centre. (A third does nothing.) */
    void pinch(int id, float x, float y) {
        if (state != PRESS && state != DRAG) return;
        second = id;
        x2 = x;
        y2 = y;
        fromDist = Math.max(1f, distance());
        fromScale = scale;
        state = PINCH;
    }

    /** The finger has rested on it for a moment: picked up, so letting go no longer swaps. False: it was not resting. */
    boolean pickUp() {
        if (state != PRESS) return false;
        state = DRAG;
        return true;
    }

    /** Finger `id` is at (x, y) now. True: the minimap moved or changed size (centreX, centreY, scale). */
    boolean move(int id, float x, float y) {
        if (!holds(id)) return false;
        if (id == first) {
            x1 = x;
            y1 = y;
        } else {
            x2 = x;
            y2 = y;
        }
        if (state == PRESS && Math.hypot(x - downX, y - downY) > DRAG_START * h) state = DRAG;
        if (state == PRESS) return false;
        final float wasX = cx, wasY = cy, was = scale;
        if (state == PINCH) {
            scale = fromScale * distance() / fromDist;
        } else {
            cx = fromX + x - downX;
            cy = fromY + y - downY;
        }
        keepOnScreen();
        return cx != wasX || cy != wasY || scale != was;
    }

    /** Finger `id` is up. SWAP: it was a tap; SAVE: the last finger of a drag or a pinch. One finger of a pinch up: the
     *  other goes on dragging. */
    Lift up(int id) {
        if (!holds(id)) return Lift.NONE;
        if (state == PINCH) {
            state = DRAG;
            if (id == first) dragFrom(second, x2, y2);
            else dragFrom(first, x1, y1);
            return Lift.NONE;
        }
        final Lift l = state == PRESS ? Lift.SWAP : Lift.SAVE;
        state = IDLE;
        return l;
    }

    /** Lets go of it (the minimap went away, the app lost focus). True: it had been picked up. */
    boolean cancel() {
        final boolean was = state == DRAG || state == PINCH;
        state = IDLE;
        return was;
    }

    boolean held() { return state != IDLE; }

    boolean holds(int id) { return state != IDLE && (id == first || (state == PINCH && id == second)); }

    /** (x, y) is on the minimap or close beside it: a second finger there pinches, whatever control it is over. */
    boolean near(float x, float y) {
        final float reach = (0.5f + NEAR) * scale;
        return Math.abs(x - cx) <= w0 * reach && Math.abs(y - cy) <= h0 * reach;
    }

    float centreX() { return cx; }
    float centreY() { return cy; }
    float scale() { return scale; }

    private void dragFrom(int id, float x, float y) {
        first = id;
        x1 = downX = x;
        y1 = downY = y;
        fromX = cx;
        fromY = cy;
    }

    private float distance() { return (float) Math.hypot(x2 - x1, y2 - y1); }

    private void keepOnScreen() {
        final float fits = Math.min(w / Math.max(1f, w0), h / Math.max(1f, h0));
        scale = Math.max(MIN_SCALE, Math.min(Math.min(MAX_SCALE, fits), scale));
        cx = within(cx, w0 * scale / 2f, w);
        cy = within(cy, h0 * scale / 2f, h);
    }

    private static float within(float v, float half, float size) {
        return Math.max(Math.min(half, size / 2f), Math.min(Math.max(size - half, size / 2f), v));
    }
}
