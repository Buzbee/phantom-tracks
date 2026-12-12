package com.ntrrecomp.engine;

import android.content.SharedPreferences;

import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Locale;
import java.util.Set;

/**
 * The launcher's note for a D-pad patched ROM: a clean dump is recommended, since both games now do what the patch
 * does. The same note and the same dumps as the PC launchers (ntr::kDpadPatchedNote, ntr::is_dpad_patched: the
 * "D-pad" entries of games/ph/game/known_roms.cpp and games/st/game/known_roms.cpp).
 */
final class PatchedRom {
    static final String NOTE = "Patched ROM: a clean dump is recommended (the D-pad controls are built in now)";

    /** SHA-1s of the D-pad patched dumps both games know. Keep in step with the known_roms.cpp tables. */
    static final Set<String> DPAD_SHA1S = new HashSet<>(Arrays.asList(
            "7e0d26d143992f1eee182b24f1abb9e7f038eacf",   // PH USA (D-pad patch)
            "2e61c66d449c64e4d79a4b8694712803f45878c1",   // PH USA (D-pad patch PT-BR)
            "8e3bbda6056c47f06fecf1a06d9f144a19283d88",   // PH Europe (D-pad patch)
            "6a63d88702c34da626e273dfca4931d52ac4551b",   // ST USA (D-pad patch v0.9c)
            "6896c1db2b3a725cb991f711a875fc2228b7620e",   // ST USA (D-pad + QoL patch v0.9c)
            "573c95f60bc0a1e6d00076066dbf84cbd2cf52c5")); // ST Europe (D-pad patch PT-BR)

    private static final String KEY = "rom_note_key";    // the ROM's size:time the answer below is for
    private static final String PATCHED = "rom_note_dpad";
    private static final Set<String> checking = new HashSet<>();

    private PatchedRom() {}

    /**
     * NOTE if the ROM is a D-pad patched dump, "" if it is not, or null while that is not known yet: the ROM is then
     * hashed once on a worker thread, and {@code done} runs (on that thread) when the answer is in the prefs.
     */
    static String note(File rom, SharedPreferences prefs, Runnable done) {
        if (!rom.isFile()) return "";
        final String key = rom.length() + ":" + rom.lastModified();
        if (key.equals(prefs.getString(KEY, ""))) return prefs.getBoolean(PATCHED, false) ? NOTE : "";
        synchronized (checking) {
            if (!checking.add(rom.getAbsolutePath())) return null;
        }
        new Thread(() -> {
            final String sha1 = sha1(rom);
            if (sha1 != null) {
                prefs.edit().putString(KEY, key).putBoolean(PATCHED, DPAD_SHA1S.contains(sha1)).apply();
            }
            synchronized (checking) {
                checking.remove(rom.getAbsolutePath());
            }
            if (sha1 != null && done != null) done.run();
        }, "rom-check").start();
        return null;
    }

    static String sha1(File f) {
        try (InputStream in = new FileInputStream(f)) {
            final MessageDigest md = MessageDigest.getInstance("SHA-1");
            final byte[] buf = new byte[1 << 16];
            int n;
            while ((n = in.read(buf)) > 0) md.update(buf, 0, n);
            final StringBuilder hex = new StringBuilder();
            for (byte b : md.digest()) hex.append(String.format(Locale.US, "%02x", b & 0xFF));
            return hex.toString();
        } catch (IOException | NoSuchAlgorithmException e) {
            return null;
        }
    }
}
