package com.ntrrecomp.engine;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

/** MIC, LID and BLOW by default: clear of the game's item, whistle, minimap and hearts, with DsPad's own places. */
public class CornerToolsTest {
    private static final float R = 0.05f, FIRST = 0.07f, LAST = 0.31f, Y = 0.08f, REACH = 0.445f, RAIL = 0.22f;  // (as in DsPad)

    /** {right end, left end} of the row from the picture's right edge, in the DS's pixels; the picture is `across` wide. */
    private static float[] row(float w, float h, float across, boolean seaMap) {
        final float scale = Math.min(w / across, h / 192), bar = (w - across * scale) / 2;
        final float unit = Math.min(h, Math.max(RAIL * h, bar) / REACH);
        final float start = (FIRST - R) * unit, end = (LAST + R) * unit;
        final float s = CornerTools.shift(start, end, Y * h + R * unit, bar, (h - 192 * scale) / 2, scale, seaMap);
        if (s == 0) return new float[] {0, 0};
        return new float[] {(start + s - bar) / scale, (end + s - bar) / scale};
    }

    @Test
    public void besideThePictureTheyStay() {
        assertEquals(0, CornerTools.shift(20, 300, 120, 420, 0, 5.6f, false), 0);
        assertEquals(0, CornerTools.shift(20, 300, 120, 300, 0, 5.6f, true), 0);
        assertEquals("above it", 0, CornerTools.shift(20, 300, 120, 0, 130, 5.6f, false), 0);
        for (float[] p : new float[][] {{2280, 1080}, {2400, 1080}, {2712, 1220}})  // (4:3 on a phone: in the bar)
            assertEquals(0, row(p[0], p[1], 256, false)[1], 0);
    }

    @Test
    public void overThePictureTheyAreClear() {
        final float[][] screens = {{2280, 1080}, {2400, 1080}, {2712, 1220}, {1920, 1080}, {1280, 800}, {2048, 1536}, {2560, 1080}};
        for (float[] p : screens)
            for (float across : new float[] {256, 308, 342, 448})
                for (boolean sea : new boolean[] {false, true}) {
                    final float[] r = row(p[0], p[1], across, sea);
                    if (r[1] == 0) continue;  // (not over the picture)
                    assertTrue("item", r[0] > 50);
                    if (sea) assertTrue("minimap", r[0] > 98 + 30);
                    assertTrue("hearts " + across + " " + p[0], across - r[1] > (sea ? 86 : 100));  // (eight: at sea 84 wide)
                }
        assertTrue("21:9 on a phone is over it", row(2280, 1080, 448, false)[0] > 0);
    }
}
