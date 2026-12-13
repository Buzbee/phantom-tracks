package com.ntrrecomp.engine;

import org.junit.Test;

import static org.junit.Assert.*;

public class MapTouchTest {
    private static final float E = 0.01f, W = 2400, H = 1080;

    // A 320 x 240 minimap in the bottom-left corner, a finger on its middle.
    private static MapTouch pressed() {
        final MapTouch m = new MapTouch();
        m.down(0, 176, 944, 176, 944, 1f, 320, 240, W, H);
        return m;
    }

    private static void at(MapTouch m, float x, float y, float scale) {
        assertEquals(x, m.centreX(), E);
        assertEquals(y, m.centreY(), E);
        assertEquals(scale, m.scale(), E);
    }

    @Test
    public void tapSwaps() {
        final MapTouch m = pressed();
        assertFalse(m.move(0, 186, 950));  // (a thumb is never quite still)
        assertEquals(MapTouch.Lift.SWAP, m.up(0));
        assertFalse(m.held());
        at(m, 176, 944, 1);
    }

    @Test
    public void dragMovesItAtOnce() {
        final MapTouch m = pressed();
        assertTrue(m.move(0, 676, 544));
        at(m, 676, 544, 1);
        assertTrue(m.move(0, 700, 500));
        at(m, 700, 500, 1);
        assertEquals(MapTouch.Lift.SAVE, m.up(0));
    }

    @Test
    public void restingPicksItUp() {
        final MapTouch m = pressed();
        assertTrue(m.pickUp());
        assertFalse(m.pickUp());
        assertTrue(m.move(0, 180, 940));
        assertEquals(MapTouch.Lift.SAVE, m.up(0));
        assertFalse(m.pickUp());
    }

    @Test
    public void staysOnTheScreen() {
        final MapTouch m = pressed();
        m.move(0, 5000, 5000);
        at(m, W - 160, H - 120, 1);
        m.move(0, -5000, -5000);
        at(m, 160, 120, 1);
        m.move(0, 676, 544);  // (back under the finger, not shifted by the edges it met)
        at(m, 676, 544, 1);
    }

    @Test
    public void pinchSizesItAboutItsCentre() {
        final MapTouch m = pressed();
        m.move(0, 1200, 540);
        m.pinch(1, 1300, 540);
        assertTrue(m.move(1, 1350, 540));
        at(m, 1200, 540, 1.5f);
        assertTrue(m.move(0, 1150, 540));
        at(m, 1200, 540, 2);
        m.move(1, 2300, 540);
        at(m, 1200, 540, MapTouch.MAX_SCALE);
        m.move(1, 1151, 540);
        at(m, 1200, 540, MapTouch.MIN_SCALE);
    }

    @Test
    public void grownInTheCornerItStaysOnTheScreen() {
        final MapTouch m = pressed();
        m.pinch(1, 276, 944);
        m.move(1, 376, 944);
        at(m, 320, H - 240, 2);
    }

    @Test
    public void eitherFingerOfAPinchGoesOnDragging() {
        for (int lifted = 0; lifted < 2; lifted++) {
            final MapTouch m = pressed();
            m.move(0, 1200, 540);
            m.pinch(1, 1300, 540);
            assertEquals(MapTouch.Lift.NONE, m.up(lifted));
            assertFalse(m.holds(lifted));
            final int left = 1 - lifted;
            m.move(left, (left == 0 ? 1200 : 1300) + 50, 540);
            at(m, 1250, 540, 1);
            assertEquals(MapTouch.Lift.SAVE, m.up(left));
        }
    }

    @Test
    public void otherFingersAreNotIts() {
        final MapTouch m = pressed();
        assertFalse(m.move(3, 900, 500));
        assertEquals(MapTouch.Lift.NONE, m.up(3));
        assertTrue(m.holds(0));
        assertTrue(m.near(350, 944));    // (just beside it)
        assertFalse(m.near(176, 700));   // (up on the D-pad)
        m.pinch(1, 276, 944);
        m.pinch(2, 900, 944);
        assertFalse(m.holds(2));
    }

    @Test
    public void cancelSaysWhetherItMoved() {
        assertFalse(new MapTouch().cancel());
        assertFalse(pressed().cancel());
        final MapTouch m = pressed();
        m.move(0, 676, 544);
        assertTrue(m.cancel());
        assertFalse(m.held());
    }
}
