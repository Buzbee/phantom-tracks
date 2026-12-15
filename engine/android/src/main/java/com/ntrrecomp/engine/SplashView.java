package com.ntrrecomp.engine;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;

/** Round 2, "A turns, B arrives", generic Android ending. The original shape-drawn mark --
 *  teal caps with gold diamonds, gold pillars, curved glass, sand -- rises on midnight with a
 *  star field, makes one real 180 degree turn with a lift and a damped overshoot, the sand
 *  settles under a soft gold bloom, perspective rails draw in beneath it, the title rises over
 *  its rule, and the whole composition crossfades in place to the already-composed Android
 *  home underneath (no black frame, no fake progress, no seam clone). The clock starts
 *  at the first draw, not at construction. A fresh press after everything was released skips
 *  with a 150 ms fade and is swallowed whole, so skipping can never click through; a held
 *  launch press is never a skip. Reduced motion is the settled composition fading in and out.
 *  Beats and the skip gate are pure logic in LauncherUx, unit-tested. Original shapes only. */
final class SplashView extends View {
    private static final int MIDNIGHT = 0xFF0B0F17, GOLD = 0xFFD9A441, GOLD_DEEP = 0xFFB9822E,
            TEAL = 0xFF146B6B, TEAL_LIGHT = 0xFF2DD4BF, TEXT = 0xFFF1F5F9,
            GLASS = 0xFFCFE8E4, SAND = 0xFFE3B45C, SAND_LIGHT = 0xFFF3D894, RAIL = 0xFF7E93AD;
    private final boolean reduced;
    private final Runnable onDone;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final LauncherUx.SkipGate gate = new LauncherUx.SkipGate();
    private long startMs = -1;   // set at the first draw: construction time is not screen time
    private boolean inputDown;
    private boolean done;

    SplashView(Context c, boolean reduced, Runnable onDone) {
        super(c);
        this.reduced = reduced;
        this.onDone = onDone;
        setClickable(true);
        setFocusable(true);
        setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);
    }

    private double now() {
        return startMs < 0 ? 0 : (SystemClock.uptimeMillis() - startMs) / 1000.0;
    }

    private void finish() {
        if (done) return;
        done = true;
        onDone.run();
    }

    @Override public boolean onTouchEvent(MotionEvent e) {
        switch (e.getActionMasked()) {
            case MotionEvent.ACTION_DOWN:
                gate.press(now(), true);   // only counts once a release was seen
                inputDown = true;
                break;
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_CANCEL:
                inputDown = false;         // swallowed: the press never reaches the launcher
                break;
            default:
                break;
        }
        invalidate();
        return true;
    }

    /** Keys and pad buttons, routed here by the host while the intro is up. A repeat is a held
     *  button, not a fresh press; the release is swallowed too. */
    boolean onKey(KeyEvent e) {
        if (e.getAction() == KeyEvent.ACTION_DOWN) {
            gate.press(now(), e.getRepeatCount() == 0);
            inputDown = true;
        } else if (e.getAction() == KeyEvent.ACTION_UP) {
            inputDown = false;
        }
        invalidate();
        return true;
    }

    private void fill(int color, double alpha) {
        paint.setShader(null);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setAlpha((int) Math.round(255 * LauncherUx.clamp01(alpha)));
    }

    private void stroke(int color, double alpha, float width) {
        paint.setShader(null);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setColor(color);
        paint.setAlpha((int) Math.round(255 * LauncherUx.clamp01(alpha)));
        paint.setStrokeWidth(Math.max(1f, width));
    }

    @Override protected void onDraw(Canvas cv) {
        if (startMs < 0) startMs = SystemClock.uptimeMillis();
        if (!inputDown) gate.noteReleased();
        final double t = now();
        if (t >= gate.end(LauncherUx.splashDuration(reduced))) { post(this::finish); return; }
        final double fade = gate.alpha(t);
        final LauncherUx.SplashState s = LauncherUx.splashState(gate.shownT(t), reduced);
        final float w = getWidth(), h = getHeight();
        if (w <= 0 || h <= 0) { postInvalidateOnAnimation(); return; }

        // Midnight, fading away at the end over the home already composed underneath.
        fill(MIDNIGHT, s.midnightAlpha * fade);
        cv.drawRect(0, 0, w, h, paint);

        // Composition: mark, rails, title, centred as one piece at any shape.
        final float m = Math.min(h * .55f, w * .86f);       // mark height
        final float total = m * 1.34f;
        final float cx = w / 2f;
        final float top = (h - total) / 2f;
        final float cy = top + m / 2f + (float) (s.markOffsetY * m);
        final float railY = top + m * 1.05f;

        // A soft teal glow behind the mark, stars, then a vignette. All original shapes.
        if (s.starsAlpha * fade > 0) {
            paint.setStyle(Paint.Style.FILL);
            paint.setShader(new RadialGradient(cx, cy, m * .85f,
                    new int[] {0x33146B6B, 0x00146B6B}, null, Shader.TileMode.CLAMP));
            paint.setAlpha((int) Math.round(255 * LauncherUx.clamp01(s.starsAlpha * fade)));
            cv.drawCircle(cx, cy, m * .85f, paint);
            paint.setShader(null);
            for (int i = 0; i < 110; i++) {
                // Deterministic field: the same stars every open, none of them twinkling.
                final double fx = frac(Math.sin(i * 127.1) * 43758.5453);
                final double fy = frac(Math.sin(i * 311.7) * 12543.1234);
                final double fb = frac(Math.sin(i * 74.7) * 24634.6345);
                fill(TEXT, s.starsAlpha * fade * (.25 + .75 * fb));
                cv.drawCircle((float) (fx * w), (float) (fy * h),
                        (float) (Math.min(w, h) * (.0012 + .0016 * fb) + .6), paint);
            }
            paint.setStyle(Paint.Style.FILL);
            paint.setShader(new RadialGradient(cx, h / 2f, Math.max(w, h) * .72f,
                    new int[] {0x00000000, 0x66000000}, new float[] {.55f, 1f}, Shader.TileMode.CLAMP));
            paint.setAlpha((int) Math.round(255 * LauncherUx.clamp01(s.midnightAlpha * fade)));
            cv.drawRect(0, 0, w, h, paint);
            paint.setShader(null);
        }

        drawRails(cv, s, cx, railY, m, w, fade);

        // The bloom the settle lands in: one soft gold swell, never a flash.
        if (s.bloom * fade > 0) {
            paint.setStyle(Paint.Style.FILL);
            paint.setShader(new RadialGradient(cx, cy, m * .62f,
                    new int[] {0x55D9A441, 0x00D9A441}, null, Shader.TileMode.CLAMP));
            paint.setAlpha((int) Math.round(255 * LauncherUx.clamp01(s.bloom * fade)));
            cv.drawCircle(cx, cy, m * .62f, paint);
            paint.setShader(null);
        }

        if (s.markAlpha * fade > 0) {
            cv.save();
            cv.translate(cx, cy);
            cv.scale((float) s.markScale, (float) s.markScale);
            cv.rotate((float) s.angleDeg);
            drawMark(cv, s, m, s.markAlpha * fade);
            cv.restore();
        }

        drawTitle(cv, s, cx, top + m * 1.24f, m, w, fade);
        postInvalidateOnAnimation();
    }

    private static double frac(double x) { return x - Math.floor(x); }

    /** The hourglass, centred on the origin, m tall: curved glass, sand, gold pillars with
     *  knobs, teal caps with gold diamonds, one glass highlight. */
    private void drawMark(Canvas cv, LauncherUx.SplashState s, float m, double alpha) {
        final float half = m / 2f;
        final float capH = m * .075f, capW = m * .40f;      // cap half-width
        final float glassTop = -half + capH, glassBot = half - capH;
        final float gw = m * .285f;                          // glass half-width at the caps
        final float neck = m * .018f;

        // Glass body, faintly filled so the sand sits in something.
        final Path glass = new Path();
        glass.moveTo(-gw, glassTop);
        glass.lineTo(gw, glassTop);
        glass.cubicTo(gw * .72f, -m * .16f, neck * 2.4f, -m * .07f, neck, 0);
        glass.cubicTo(neck * 2.4f, m * .07f, gw * .72f, m * .16f, gw, glassBot);
        glass.lineTo(-gw, glassBot);
        glass.cubicTo(-gw * .72f, m * .16f, -neck * 2.4f, m * .07f, -neck, 0);
        glass.cubicTo(-neck * 2.4f, -m * .07f, -gw * .72f, -m * .16f, -gw, glassTop);
        glass.close();
        fill(0xFF12303A, alpha * .55);
        cv.drawPath(glass, paint);

        // Sand, clipped to the glass: the upper bulb's fill with a settling surface, the thin
        // stream once it is upright, and the pile below growing into its rest shape.
        cv.save();
        cv.clipPath(glass);
        final float surface = -m * .245f + (float) (s.settle * m * .012f);
        final Path upper = new Path();
        upper.moveTo(-gw, surface);
        upper.quadTo(0, surface + m * (float) (.010 + .020 * s.settle), gw, surface);
        upper.lineTo(gw, m * .02f);
        upper.lineTo(-gw, m * .02f);
        upper.close();
        fill(SAND, alpha);
        cv.drawPath(upper, paint);
        fill(SAND_LIGHT, alpha);
        cv.drawRect(-gw, surface, gw, surface + m * .016f, paint);
        final float pileH = m * (float) (.115 + .035 * s.settle);
        final Path pile = new Path();
        pile.moveTo(-gw * .96f, glassBot);
        pile.quadTo(-gw * .30f, glassBot - pileH * .72f, 0, glassBot - pileH);
        pile.quadTo(gw * .30f, glassBot - pileH * .72f, gw * .96f, glassBot);
        pile.close();
        fill(SAND, alpha);
        cv.drawPath(pile, paint);
        if (s.settle > 0) {  // the stream, only once the turn has brought it upright
            stroke(SAND_LIGHT, alpha * s.settle, m * .007f);
            cv.drawLine(0, m * .01f, 0, glassBot - pileH + m * .01f, paint);
        }
        cv.restore();

        stroke(GLASS, alpha, m * .010f);
        cv.drawPath(glass, paint);
        // One highlight down the upper-left glass.
        final Path shine = new Path();
        shine.moveTo(-gw * .62f, glassTop + m * .035f);
        shine.cubicTo(-gw * .34f, -m * .20f, -m * .045f, -m * .13f, -m * .035f, -m * .055f);
        stroke(TEXT, alpha * .38, m * .012f);
        cv.drawPath(shine, paint);

        // Gold pillars with knobs.
        for (int side = -1; side <= 1; side += 2) {
            final float x = side * m * .345f;
            fill(GOLD_DEEP, alpha);
            cv.drawRoundRect(new RectF(x - m * .016f, glassTop - m * .01f, x + m * .016f, glassBot + m * .01f),
                    m * .016f, m * .016f, paint);
            fill(GOLD, alpha);
            cv.drawRect(x - m * .016f, glassTop, x - m * .004f, glassBot, paint);
            for (float fy : new float[] {-.30f, 0f, .30f}) {
                fill(GOLD, alpha);
                cv.drawRoundRect(new RectF(x - m * .028f, m * fy - m * .020f, x + m * .028f, m * fy + m * .020f),
                        m * .018f, m * .018f, paint);
            }
        }

        // Teal caps, pale rim, three gold diamonds each.
        for (int side = -1; side <= 1; side += 2) {
            final float cyy = side * (half - capH / 2f);
            final RectF cap = new RectF(-capW, cyy - capH / 2f, capW, cyy + capH / 2f);
            fill(TEAL, alpha);
            cv.drawRoundRect(cap, capH / 2f, capH / 2f, paint);
            fill(TEAL_LIGHT, alpha * .35);
            cv.drawRoundRect(new RectF(-capW, cyy - capH / 2f, capW, cyy - capH * .08f),
                    capH / 2f, capH / 2f, paint);
            stroke(GLASS, alpha, m * .008f);
            cv.drawRoundRect(cap, capH / 2f, capH / 2f, paint);
            for (float fx : new float[] {-.20f, 0f, .20f}) diamond(cv, m * fx, cyy, m * .020f, GOLD, alpha);
        }
    }

    private void diamond(Canvas cv, float x, float y, float r, int color, double alpha) {
        final Path p = new Path();
        p.moveTo(x, y - r);
        p.lineTo(x + r, y);
        p.lineTo(x, y + r);
        p.lineTo(x - r, y);
        p.close();
        fill(color, alpha);
        cv.drawPath(p, paint);
    }

    /** Rails in perspective under the mark, drawing in from the horizon: two rails converging,
     *  sleepers spacing out as they come toward the viewer. Their own clock (0.95-1.45). */
    private void drawRails(Canvas cv, LauncherUx.SplashState s, float cx, float y, float m, float w, double fade) {
        final double p = LauncherUx.smooth(s.railsP);
        if (p <= 0 || s.railsAlpha * fade <= 0) return;
        final float drop = m * .085f;
        final float farHalf = m * .13f;
        final float nearHalf = Math.min(m * .46f, w * .46f);
        final float endY = y + (float) (drop * p);
        final float endHalf = farHalf + (nearHalf - farHalf) * (float) p;
        stroke(RAIL, s.railsAlpha * fade, m * .007f);
        cv.drawLine(cx - farHalf, y, cx - endHalf, endY, paint);
        cv.drawLine(cx + farHalf, y, cx + endHalf, endY, paint);
        for (int i = 0; i < 6; i++) {
            final double f = Math.pow(i / 5.0, 1.55);       // perspective spacing
            if (f > p) continue;
            final float sy = y + (float) (drop * f);
            final float sh = (farHalf + (nearHalf - farHalf) * (float) f) * 1.12f;
            stroke(RAIL, s.railsAlpha * fade * (.45 + .55 * f), m * (float) (.005 + .006 * f));
            cv.drawLine(cx - sh, sy, cx + sh, sy, paint);
        }
    }

    private void drawTitle(Canvas cv, LauncherUx.SplashState s, float cx, float y, float m, float w, double fade) {
        final double alpha = s.titleAlpha * fade;
        if (alpha <= 0) return;
        final float ty = y + (float) (s.titleRise * m);
        fill(TEXT, alpha);
        paint.setTextAlign(Paint.Align.CENTER);
        paint.setTypeface(Typeface.create(Typeface.SERIF, Typeface.BOLD));
        paint.setLetterSpacing(.14f);
        float size = m * .105f;
        paint.setTextSize(size);
        final float measured = paint.measureText("PHANTOM TRACKS");
        if (measured > w * .92f) {                          // phone width: shrink, never clip
            size *= w * .92f / measured;
            paint.setTextSize(size);
        }
        cv.drawText("PHANTOM TRACKS", cx, ty, paint);
        paint.setLetterSpacing(0f);
        paint.setTypeface(Typeface.DEFAULT);
        // The rule under it: teal into gold, a diamond at the centre, drawing out.
        if (s.ruleP > 0) {
            final float ry = ty + m * .055f;
            final float half = Math.min(m * .34f, w * .36f) * (float) s.ruleP;
            final float gap = m * .035f;
            stroke(TEAL_LIGHT, alpha * .9, m * .006f);
            cv.drawLine(cx - half, ry, cx - gap, ry, paint);
            stroke(GOLD, alpha * .9, m * .006f);
            cv.drawLine(cx + gap, ry, cx + half, ry, paint);
            diamond(cv, cx, ry, m * .016f, GOLD, alpha);
        }
    }
}
