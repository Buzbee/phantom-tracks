package com.ntrrecomp.engine;

import android.content.Context;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Build;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.util.HashMap;
import java.util.Map;

/** The launcher's music on Android, mirroring the PC behaviour (pc_launcher_music.cpp) without
 *  SDL: a per-game track made in a background thread from the player's own ROM by the shared
 *  platform-free renderer (title_music.cpp, in the tiny libntrmusic.so) and cached as a WAV in
 *  private player data, exact-tag reuse, a 300 ms settle so scrolling tracks abandons the ones
 *  passed, a generation gate so a late render can never resurrect under a game, the old track
 *  out over 0.25 s and the new in over 0.60 s, quadratic volume, and silence on any failure.
 *  Playback is one AudioTrack in stream mode fed by a writer thread reading the cache in place
 *  and looping at the track's real loop start (MediaPlayer cannot do that, so it is not used).
 *  Short sounds are rendered in memory only and never written down. The player's own WAVs are
 *  not offered on Android yet: the cache lives in the app's private folder, which is no place
 *  to ask anyone to put files. If the native library is missing, everything here is silence
 *  and the options rows are not shown at all -- no dead toggles. */
final class LauncherMusic {
    enum Status { None, Making, On, Failed }

    static final int SHOT_PUZZLE = 0, SHOT_FAIRY = 1;
    private static final int RATE = 32000, CHANNELS = 2, CHUNK_FRAMES = 1024;

    private static Boolean loaded;

    static synchronized boolean available() {
        if (loaded == null) {
            try {
                System.loadLibrary("ntrmusic");
                loaded = true;
            } catch (UnsatisfiedLinkError | SecurityException e) {
                loaded = false;
            }
        }
        return loaded;
    }

    private static native int nativeTrackCount(String game);
    private static native int nativeTrackIndex(String game, String pref);
    private static native String nativeChoiceForIndex(String game, int index);
    private static native void nativeBegin(long generation);
    private static native long[] nativeEnsureTrack(String game, int index, String romPath,
                                                   String cachePath, long generation);
    private static native short[] nativeShot(String romPath, int kind);
    private static native short[] nativeLaunchShot(String game, String romPath, int choice);

    int trackCount(String game) { return available() ? nativeTrackCount(game) : 0; }
    int trackIndex(String game, String pref) {
        return available() ? nativeTrackIndex(game, pref == null ? "" : pref) : -1;
    }
    String choiceForIndex(String game, int index) {
        return available() ? nativeChoiceForIndex(game, index) : "off";
    }

    private final Context context;
    private final Runnable onStatusChanged;
    private final LauncherUx.Generation gate = new LauncherUx.Generation();
    private final Object lock = new Object();
    private final Map<String, short[]> shotCache = new HashMap<>();

    private volatile Status status = Status.None;
    private String key = "";
    private double volume = LauncherUx.volumeGain(LauncherUx.DEFAULT_VOLUME);
    private double gain, target;
    private RandomAccessFile source;
    private long dataOffset, frames, loopStart, at;
    private short[] shot;
    private int shotAt;
    private double shotGain = 1;
    private AudioTrack track;
    private Thread writer;
    private volatile boolean writerRunning;
    private volatile boolean focusHeld = true;
    private AudioFocusRequest focusRequest;

    LauncherMusic(Context c, Runnable onStatusChanged) {
        this.context = c.getApplicationContext();
        this.onStatusChanged = onStatusChanged;
    }

    Status status() { return status; }

    private void setStatus(Status s) {
        if (status == s) return;
        status = s;
        if (onStatusChanged != null) onStatusChanged.run();
    }

    void setVolume(int volume10) {
        synchronized (lock) { volume = LauncherUx.volumeGain(volume10); }
    }

    /** Idempotent owner, called at the end of every refresh: the same want again is a no-op, so
     *  a redraw, an intro skip or a replay never restarts the music. */
    void ensure(String game, String pref, File rom, int volume10) {
        setVolume(volume10);
        if (!available()) { setStatus(Status.None); return; }
        final int index = trackIndex(game, pref);
        final boolean hasRom = rom != null && rom.isFile();
        final String want = LauncherUx.musicWantKey(game, index,
                hasRom ? rom.getAbsolutePath() : "", hasRom ? rom.lastModified() : 0,
                hasRom ? rom.length() : 0);
        final long generation;
        synchronized (lock) {
            if (want.equals(key)) return;
            key = want;
            target = 0;                       // the old one fades out over 0.25 s
            generation = gate.invalidate();   // and any render still out is abandoned
        }
        nativeBegin(generation);
        if (index < 0 || !hasRom) { setStatus(Status.None); return; }
        setStatus(Status.Making);
        startWriter();
        final File cache = new File(new File(context.getFilesDir(), "music"), game + ".wav");
        final Thread t = new Thread(() -> load(game, index, rom, cache, generation), "launcher-music");
        t.setDaemon(true);
        t.start();
    }

    private void load(String game, int index, File rom, File cache, long generation) {
        try {
            Thread.sleep(300);  // settle: tracks scrolled past are abandoned before any work
        } catch (InterruptedException e) {
            return;
        }
        if (!gate.accept(generation)) return;
        final long[] info;
        try {
            info = nativeEnsureTrack(game, index, rom.getAbsolutePath(), cache.getAbsolutePath(), generation);
        } catch (RuntimeException e) {
            if (gate.accept(generation)) setStatus(Status.Failed);
            return;
        }
        if (!gate.accept(generation)) return;
        // {dataOffset, frames, loopStart, rate, channels}: our own cache is 32 kHz stereo.
        if (info == null || info.length < 5 || info[1] <= 0 || info[3] != RATE || info[4] != CHANNELS) {
            setStatus(Status.Failed);
            return;
        }
        final RandomAccessFile f;
        try {
            f = new RandomAccessFile(cache, "r");
        } catch (IOException e) {
            setStatus(Status.Failed);
            return;
        }
        synchronized (lock) {
            if (!gate.accept(generation)) {
                try { f.close(); } catch (IOException ignored) {}
                return;
            }
            closeSourceLocked();
            source = f;
            dataOffset = info[0];
            frames = info[1];
            loopStart = info[2];
            at = 0;
            gain = 0;
            target = 1;                       // in over 0.60 s
        }
        setStatus(Status.On);
    }

    private short[] shotSamples(int kind, File rom) {
        final String cacheKey = kind + "|" + LauncherUx.fileStamp(rom.getAbsolutePath(),
                rom.lastModified(), rom.length());
        synchronized (lock) {
            final short[] hit = shotCache.get(cacheKey);
            if (hit != null) return hit;
        }
        short[] samples;
        try {
            samples = nativeShot(rom.getAbsolutePath(), kind);
        } catch (RuntimeException e) {
            return null;
        }
        if (samples == null || samples.length < 2) return null;
        synchronized (lock) { shotCache.put(cacheKey, samples); }
        return samples;
    }

    private short[] launchSamples(String game, int choice, File rom) {
        final String cacheKey = "launch|" + game + "|" + LauncherUx.clampLaunchSound(choice) + "|"
                + LauncherUx.fileStamp(rom.getAbsolutePath(), rom.lastModified(), rom.length());
        synchronized (lock) {
            final short[] hit = shotCache.get(cacheKey);
            if (hit != null) return hit;
        }
        short[] samples;
        try {
            samples = nativeLaunchShot(game, rom.getAbsolutePath(), choice);
        } catch (RuntimeException e) {
            return null;
        }
        if (samples == null || samples.length < 2) return null;
        synchronized (lock) { shotCache.put(cacheKey, samples); }
        return samples;
    }

    /** Make the chosen jingle ahead of time (in memory only) so Play does not wait on a render. */
    void preloadLaunch(String game, int choice, File rom) {
        if (!available() || rom == null || !rom.isFile()) return;
        final Thread t = new Thread(() -> launchSamples(game, choice, rom), "launcher-jingle-preload");
        t.setDaemon(true);
        t.start();
    }

    /** The chosen jingle on Play/Continue, from that game's own ROM, in memory only.
     *  Music stops first; the jingle plays on its own track while the launcher is still in
     *  front, and done runs after its real length (capped at 4.5 s, headroom over the
     *  longest sound offered), or at once on any failure or at zero volume, so it is
     *  neither clipped instantly nor a hostage. */
    void playLaunchJingle(String game, int choice, File rom, Runnable done) {
        stop();
        final Thread t = new Thread(() -> {
            try {
                if (!available() || rom == null || !rom.isFile()) return;
                final double gain;
                synchronized (lock) { gain = .55 * volume; }
                if (gain <= 0) return;
                final short[] raw = launchSamples(game, choice, rom);
                final long ms = raw == null ? 0 : LauncherUx.launchJingleMs(raw.length, RATE, CHANNELS);
                if (ms <= 0) return;
                final short[] samples = new short[raw.length];
                for (int i = 0; i < raw.length; i++) samples[i] = clamp16(raw[i] * gain);
                final AudioTrack tr = new AudioTrack.Builder()
                        .setAudioAttributes(new AudioAttributes.Builder()
                                .setUsage(AudioAttributes.USAGE_GAME)
                                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
                                .build())
                        .setAudioFormat(new AudioFormat.Builder()
                                .setSampleRate(RATE)
                                .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                                .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                                .build())
                        .setBufferSizeInBytes(samples.length * 2)
                        .setTransferMode(AudioTrack.MODE_STATIC)
                        .build();
                try {
                    if (tr.getState() != AudioTrack.STATE_INITIALIZED) return;
                    requestFocus();
                    tr.write(samples, 0, samples.length);
                    tr.play();
                    Thread.sleep(ms);
                } finally {
                    try { tr.pause(); tr.flush(); } catch (RuntimeException ignored) {}
                    tr.release();
                    abandonFocus();
                }
            } catch (Exception ignored) {
                // silence, and the launch still happens below
            } finally {
                done.run();
            }
        }, "launcher-jingle");
        t.setDaemon(true);
        t.start();
    }

    /** One short provisional sound from the player's own ROM, in memory only, on game select. */
    void triggerShot(int kind, File rom) {
        if (!available() || rom == null || !rom.isFile()) return;
        startWriter();
        final long generation = gate.begin();
        final String cacheKey = kind + "|" + LauncherUx.fileStamp(rom.getAbsolutePath(),
                rom.lastModified(), rom.length());
        final Thread t = new Thread(() -> {
            short[] samples;
            synchronized (lock) { samples = shotCache.get(cacheKey); }
            if (samples == null) {
                try {
                    samples = nativeShot(rom.getAbsolutePath(), kind);
                } catch (RuntimeException e) {
                    samples = null;
                }
                if (samples == null || samples.length < 2) return;   // silence, honestly
                synchronized (lock) { shotCache.put(cacheKey, samples); }
            }
            synchronized (lock) {
                if (!gate.accept(generation)) return;  // stopped for a launch meanwhile: dropped
                shot = samples;
                shotAt = 0;
                shotGain = kind == SHOT_FAIRY ? .30 : .55;
            }
        }, "launcher-shot");
        t.setDaemon(true);
        t.start();
    }

    /** Before a game starts, and on pause: silence now, and no late render or jingle can
     *  resurrect. ensure() on the next refresh starts it again from the top. */
    void stop() {
        final long generation;
        synchronized (lock) {
            generation = gate.invalidate();
            key = "";
            shot = null;
            shotAt = 0;
            gain = 0;
            target = 0;
            closeSourceLocked();
        }
        if (available()) nativeBegin(generation);
        status = Status.None;  // no callback: a posted refresh must not restart it
        stopWriter();
    }

    private void closeSourceLocked() {
        if (source != null) {
            try { source.close(); } catch (IOException ignored) {}
            source = null;
        }
        frames = 0;
        at = 0;
    }

    // ---- AudioTrack writer ------------------------------------------------------------------

    private synchronized void startWriter() {
        if (writerRunning) return;
        final int min = AudioTrack.getMinBufferSize(RATE, AudioFormat.CHANNEL_OUT_STEREO,
                AudioFormat.ENCODING_PCM_16BIT);
        if (min <= 0) return;
        final AudioTrack tr;
        try {
            tr = new AudioTrack.Builder()
                    .setAudioAttributes(new AudioAttributes.Builder()
                            .setUsage(AudioAttributes.USAGE_GAME)
                            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                            .build())
                    .setAudioFormat(new AudioFormat.Builder()
                            .setSampleRate(RATE)
                            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
                            .setChannelMask(AudioFormat.CHANNEL_OUT_STEREO)
                            .build())
                    .setBufferSizeInBytes(Math.max(min, CHUNK_FRAMES * CHANNELS * 2 * 4))
                    .setTransferMode(AudioTrack.MODE_STREAM)
                    .build();
        } catch (RuntimeException e) {
            return;
        }
        if (tr.getState() != AudioTrack.STATE_INITIALIZED) { tr.release(); return; }
        requestFocus();
        track = tr;
        writerRunning = true;
        tr.play();
        writer = new Thread(this::writeLoop, "launcher-audio");
        writer.setDaemon(true);
        writer.start();
    }

    private synchronized void stopWriter() {
        writerRunning = false;
        final AudioTrack tr = track;
        track = null;
        writer = null;
        if (tr != null) {
            try { tr.pause(); tr.flush(); } catch (RuntimeException ignored) {}
            tr.release();
        }
        abandonFocus();
    }

    private void requestFocus() {
        final AudioManager am = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
        if (am == null) return;
        focusHeld = true;
        if (Build.VERSION.SDK_INT >= 26) {
            focusRequest = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                    .setAudioAttributes(new AudioAttributes.Builder()
                            .setUsage(AudioAttributes.USAGE_GAME)
                            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                            .build())
                    .setOnAudioFocusChangeListener(change ->
                            focusHeld = change == AudioManager.AUDIOFOCUS_GAIN)
                    .build();
            am.requestAudioFocus(focusRequest);
        }
    }

    private void abandonFocus() {
        final AudioManager am = (AudioManager) context.getSystemService(Context.AUDIO_SERVICE);
        if (am != null && focusRequest != null && Build.VERSION.SDK_INT >= 26) {
            am.abandonAudioFocusRequest(focusRequest);
        }
        focusRequest = null;
        focusHeld = true;
    }

    private void writeLoop() {
        final short[] out = new short[CHUNK_FRAMES * CHANNELS];
        final byte[] bytes = new byte[CHUNK_FRAMES * CHANNELS * 2];
        while (writerRunning) {
            final AudioTrack tr = track;
            if (tr == null) return;
            final boolean audible;
            synchronized (lock) {
                audible = focusHeld && ((source != null && (gain > 0 || target > 0))
                        || (shot != null && shotAt + 1 < shot.length));
                if (audible) mixLocked(out, bytes);
            }
            if (!audible) {
                try { Thread.sleep(25); } catch (InterruptedException e) { return; }
                continue;
            }
            final int n = tr.write(out, 0, out.length);
            if (n < 0) return;
        }
    }

    /** One chunk: the track read in place (wrapping at its real loop start), faded, with any
     *  one-shot mixed over it, all at the quadratic volume. Caller holds the lock; the file
     *  reads are one contiguous span per loop segment, so the lock is held briefly. */
    private void mixLocked(short[] out, byte[] bytes) {
        java.util.Arrays.fill(out, (short) 0);
        final double gainFrom = gain;
        gain = LauncherUx.fadeStep(gain, target, CHUNK_FRAMES, RATE);
        if (source != null && frames > 0 && (gainFrom > 0 || gain > 0)) {
            int doneFrames = 0;
            while (doneFrames < CHUNK_FRAMES) {
                at = LauncherUx.loopFrame(at, frames, loopStart);
                final int span = (int) Math.min(CHUNK_FRAMES - doneFrames, frames - at);
                if (span <= 0) break;
                final int want = span * CHANNELS * 2;
                int got = 0;
                try {
                    source.seek(dataOffset + at * CHANNELS * 2L);
                    while (got < want) {
                        final int n = source.read(bytes, got, want - got);
                        if (n < 0) break;
                        got += n;
                    }
                } catch (IOException e) {
                    closeSourceLocked();
                    break;
                }
                final int have = got / (CHANNELS * 2);
                for (int i = 0; i < have; i++) {
                    final double g = LauncherUx.lerp(gainFrom, gain,
                            (doneFrames + i) / (double) CHUNK_FRAMES) * volume;
                    for (int ch = 0; ch < CHANNELS; ch++) {
                        final int b = (i * CHANNELS + ch) * 2;
                        final int v = (bytes[b] & 0xFF) | (bytes[b + 1] << 8);
                        out[(doneFrames + i) * CHANNELS + ch] = clamp16(v * g);
                    }
                }
                at += have;
                doneFrames += Math.max(have, span);  // a short file pads with silence, never spins
                if (have < span) at = frames;        // and loops next chunk
            }
        }
        if (shot != null) {
            for (int i = 0; i < CHUNK_FRAMES && shotAt + 1 < shot.length; i++) {
                for (int ch = 0; ch < CHANNELS; ch++) {
                    final int o = i * CHANNELS + ch;
                    out[o] = clamp16(out[o] + shot[shotAt + ch] * shotGain * volume);
                }
                shotAt += CHANNELS;
            }
            if (shotAt + 1 >= shot.length) { shot = null; shotAt = 0; }
        }
    }

    private static short clamp16(double v) {
        return (short) Math.max(-32768, Math.min(32767, Math.round(v)));
    }
}
