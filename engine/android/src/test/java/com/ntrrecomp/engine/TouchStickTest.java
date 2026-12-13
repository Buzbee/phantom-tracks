package com.ntrrecomp.engine;

import org.junit.Test;

import static org.junit.Assert.*;

public class TouchStickTest {
    private static final float E = 0.001f, W = 2400, H = 1080, TRAVEL = 100;

    private static TouchStick at(float px, float py, boolean floating) {
        final TouchStick s = new TouchStick();
        s.down(260, 670, px, py, TRAVEL, floating, W, H);
        return s;
    }

    private static void push(TouchStick s, float x, float y) {
        assertEquals(x, s.x(), E);
        assertEquals(y, s.y(), E);
    }

    @Test
    public void fixedStickPushesFromItsDrawnCentre() {
        final TouchStick s = at(310, 670, false);
        assertTrue(s.held());
        push(s, 0.5f, 0);
        s.move(260, 620);
        push(s, 0, -0.5f);
        s.move(260, 1000);  // (past the rim: a full push, and the centre stays)
        push(s, 0, 1);
        assertEquals(260, s.centreX(), E);
        assertEquals(670, s.centreY(), E);
    }

    @Test
    public void floatingStickStartsAtRestUnderTheThumb() {
        final TouchStick s = at(150, 900, true);
        push(s, 0, 0);
        assertEquals(150, s.centreX(), E);
        assertEquals(900, s.centreY(), E);
        s.move(200, 900);
        push(s, 0.5f, 0);
        assertEquals(150, s.centreX(), E);
    }

    @Test
    public void floatingStickTrailsTheThumbPastTheRim() {
        final TouchStick s = at(300, 600, true);
        s.move(600, 600);
        push(s, 1, 0);
        assertEquals(500, s.centreX(), E);
        s.move(400, 600);  // (turned round: a full push the other way in twice the travel)
        push(s, -1, 0);
        assertEquals(500, s.centreX(), E);
    }

    @Test
    public void aPushIsNeverLongerThanOne() {
        final TouchStick s = at(260, 670, false);
        s.move(1260, 1670);
        assertEquals(1, Math.hypot(s.x(), s.y()), E);
        assertEquals(s.x(), s.y(), E);
    }

    @Test
    public void floatingStickReachesAFullPushTowardANearEdge() {
        final TouchStick s = at(60, 900, true);
        push(s, 0, 0);
        s.move(0, 900);
        push(s, -1, 0);
        // (at the very edge the centre is half a travel in)
        assertEquals(50, at(5, 900, true).centreX(), E);
        // A window smaller than the stick itself still gives a centre.
        final TouchStick small = new TouchStick();
        small.down(0, 0, 20, 20, TRAVEL, true, 50, 50);
        assertFalse(Float.isNaN(small.x()) || Float.isNaN(small.centreX()));
    }

    @Test
    public void letGoIsAtRest() {
        final TouchStick s = at(360, 670, false);
        push(s, 1, 0);
        s.up();
        assertFalse(s.held());
        push(s, 0, 0);
        s.move(360, 670);  // (a late move of a finger already gone)
        push(s, 0, 0);
    }
}
