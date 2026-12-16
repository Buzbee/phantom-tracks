#include "launcher_ux_logic.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
int main() {
    using namespace ntr::launcher_ux;
    auto near = [](double a, double b) { return std::abs(a - b) < 1e-6; };
    // PC layout: the sidebar, and the scene whole in its own aspect.
    assert(near(kRailW, 220) && near(kMainX, 248) && near(kDesignW, 1280) && near(kDesignH, 720));
    assert(near(kHomeSceneH, 475.2));
    {   // 2000x1440 in the home panel: the whole panel, nothing cropped
        const RectD r = contain_rect(kSceneW, kSceneH, {248, 92, kHomeSceneW, kHomeSceneH});
        assert(near(r.x, 248) && near(r.y, 92) && near(r.w, 660) && near(r.h, 475.2));
    }
    {   // a wide box contains instead of cover-cropping the top off
        const RectD r = contain_rect(kSceneW, kSceneH, {0, 0, 1000, 360});
        assert(near(r.h, 360) && near(r.w, 500) && near(r.x, 250) && near(r.y, 0));
    }
    {   // the continue picture's bottom screen (256x192) fits whole too
        const RectD r = contain_rect(256, 192, {248, 92, 660, 475.2});
        assert(r.w <= 660 && near(r.h, 475.2) && near(r.w / r.h, 256.0 / 192));
    }
    // The intro plays on every open: a fresh process shows it whatever the
    // retired splash_seen key says, a view rebuild does not repeat it, and
    // Replay asks again on purpose.
    assert(intro_on_open(false, false, false) && intro_on_open(false, false, true));
    assert(!intro_on_open(true, false, true) && !intro_on_open(true, false, false));
    assert(intro_on_open(true, true, true));
    // Intro boundaries (round 2): one real 180 turn, settle, seam, parting.
    assert(near(splash_state(0, false).mark_alpha, 0));
    assert(near(splash_state(.38, false).angle_deg, 0));
    assert(std::abs(splash_state(.73, false).angle_deg - 90) < 1);
    assert(near(splash_state(1.08, false).angle_deg, 180));
    assert(splash_state(1.20, false).angle_deg > 180);  // damped overshoot
    assert(near(splash_state(1.28, false).settle, 1) && splash_state(1.30, false).bloom > 0);
    assert(near(splash_state(.95, false).rails_p, 0) && near(splash_state(1.45, false).rails_p, 1));
    assert(near(splash_state(1.48, false).title_alpha, 1));
    assert(near(splash_state(2.32, false).seam_p, 0) && near(splash_state(2.52, false).seam_p, 1));
    assert(near(splash_state(2.48, false).part_p, 0) && near(splash_state(3.00, false).part_p, 1));
    assert(near(splash_state(2.72, false).title_alpha, 0) && near(splash_state(2.98, false).mark_alpha, 0));
    SplashClock c; assert(near(splash_state(2.00, false).title_alpha, 1) && near(splash_state(2.00, false).seam_p, 0));  // dwell
    SplashClock c2; (void)c2; assert(near(c.duration(), 3.00));
    assert(!c.step(0.5, true) && c.skip_at < 0);       // held at launch is not a skip
    assert(!c.step(0.1, false) && !c.step(0.1, true) && c.skip_at > 0);
    assert(near(c.shown_t(), c.skip_at) && c.step(0.2, false));  // 150 ms skip fade
    SplashClock r; r.fade_only = true; assert(near(r.duration(), 1.70));
    assert(near(splash_state(0, true).part_p, 0) && near(splash_state(1.70, true).midnight_alpha, 0));
    assert(splash_state(.6, true).mark_alpha > .9 && near(splash_state(.6, true).seam_p, 0));
    // Per-game music: independent keys, stored by sequence number, own WAVs.
    const std::vector<int> ph{11, 22, 33}, st{44, 55};
    const std::vector<std::string> files{"mine.wav"};
    assert(music_key("ph") != music_key("st"));
    assert(parse_music_choice("", ph, files).track == 0);
    assert(parse_music_choice("off", ph, files).track == -1);
    assert(parse_music_choice("track 33", ph, files).track == 2);
    assert(parse_music_choice("track 33", st, files).track == 0);  // unknown for that game: title
    assert(format_music_choice({2, ""}, ph) == "track 33");
    assert(parse_music_choice("file mine.wav", ph, files).file == "mine.wav");
    assert(parse_music_choice("file gone.wav", ph, files).file.empty());
    assert(music_row_index({-1, ""}, ph, files) == 0 && music_row_index({0, ""}, ph, files) == 1);
    assert(music_row_index({2, ""}, ph, files) == 3 && music_row_index({0, "mine.wav"}, ph, files) == 4);
    assert(music_choice_for_row(4, ph, files).file == "mine.wav");
    assert(music_choice_for_row(0, ph, files).track == -1);
    assert(near(volume_gain(8), .64) && near(volume_gain(10), 1) && near(volume_gain(0), 0));
    assert(continue_picture_key("ph") != continue_picture_key("st"));
    // Stop on launch: a late one-shot render cannot resurrect.
    ShotGate g; const uint64_t asked = g.begin(); assert(g.accept(asked));
    g.invalidate();  // music.stop() before the game spawns
    assert(!g.accept(asked) && g.accept(g.begin()));
    assert(picture_current(1000, 1500) && !picture_current(1000, 2000));
    // Continue picture choice: resume.png is what the PC games write; a
    // stale bottom capture never shadows it, the newest current one wins.
    assert(choose_continue_picture(1000, -1, 1002) == 2);
    assert(choose_continue_picture(1000, 1001, -1) == 1);
    assert(choose_continue_picture(10000, 1000, 10002) == 2);   // stale bottom, fresh resume.png
    assert(choose_continue_picture(1000, 900, 1002) == 2);       // both current, resume.png newer
    assert(choose_continue_picture(1000, 1002, 1002) == 1);      // tie: the dedicated capture
    assert(choose_continue_picture(10000, 1000, 2000) == 0);     // nothing current: the scene
    assert(choose_continue_picture(1000, -1, -1) == 0);
    // The cache key is path + mtime + size, never the path alone: quitting a
    // game rewrites the same path, and that must be a miss.
    const PictureStamp was{"states/resume.png", 1000, 5000, true};
    assert(picture_cache_current(was, was));
    assert(!picture_cache_current(was, {"states/resume.png", 2000, 5000, true}));  // new mtime, same size
    assert(!picture_cache_current(was, {"states/resume.png", 1000, 6000, true}));  // new size
    assert(!picture_cache_current(was, {"states/resume.png", 0, 0, false}));       // gone
    assert(!picture_cache_current(was, {"other/resume.png", 1000, 5000, true}));
    assert(clamp_sounds(9) == 2 && clamp_sounds(-1) == 0);
    // The launch jingle: the only launcher sound, on Play/Continue and
    // nowhere else. One row over two stored keys, the same names in both
    // games from each game's own archive, and the wait is the real length
    // under a cap with headroom.
    assert(clamp_launch_sound(0) == kLaunchPuzzle && clamp_launch_sound(5) == kLaunchOff);
    assert(clamp_launch_sound(-1) == kLaunchPuzzle && clamp_launch_sound(99) == kLaunchPuzzle);
    assert(launch_jingle_wanted(1, kLaunchPuzzle, true) && launch_jingle_wanted(2, kLaunchGem, true));
    assert(!launch_jingle_wanted(0, kLaunchPuzzle, true));   // sounds off: no delay
    assert(!launch_jingle_wanted(1, kLaunchOff, true) && !launch_jingle_wanted(2, kLaunchOff, true));
    assert(!launch_jingle_wanted(1, kLaunchPuzzle, false));  // no ROM: silence
    // The derived row, full migration table. Missing keys read as the
    // callers' defaults: launcher_sounds 0, launch_sound 0 (the puzzle).
    assert(launch_row_choice(0, 0) == kLaunchOff);            // fresh install: Off
    assert(launch_row_choice(0, kLaunchPuzzle) == kLaunchOff);
    assert(launch_row_choice(0, kLaunchGem) == kLaunchOff);   // sounds off wins, any choice
    assert(launch_row_choice(0, kLaunchOff) == kLaunchOff);
    assert(launch_row_choice(1, 0) == kLaunchPuzzle);         // on, launch_sound missing
    assert(launch_row_choice(2, 0) == kLaunchPuzzle);         // legacy test mode, missing: puzzle
    for (int sounds : {1, 2})
        for (int c : {kLaunchPuzzle, kLaunchItem, kLaunchSmallItem, kLaunchHeart, kLaunchGem})
            assert(launch_row_choice(sounds, c) == c);         // on or legacy: that sound
    assert(launch_row_choice(1, kLaunchOff) == kLaunchOff);
    assert(launch_row_choice(2, kLaunchOff) == kLaunchOff);
    assert(launch_row_choice(1, 99) == kLaunchPuzzle);        // unknown choice: puzzle
    assert(launch_row_choice(1, -1) == kLaunchPuzzle);
    assert(launch_row_choice(9, kLaunchGem) == kLaunchGem);   // unknown sounds clamps to legacy on
    assert(launch_row_choice(-1, kLaunchGem) == kLaunchOff);  // and below zero to off
    assert(launch_jingle_wanted(2, 0, true));                  // legacy config still jingles
    assert(!launch_jingle_wanted(0, kLaunchGem, true));
    assert(launch_sequence("ph", kLaunchPuzzle) == -1 && launch_sequence("st", kLaunchOff) == -1);
    assert(launch_sequence("ph", kLaunchItem) == 40 && launch_sequence("ph", kLaunchSmallItem) == 41);
    assert(launch_sequence("ph", kLaunchHeart) == 45 && launch_sequence("ph", kLaunchGem) == 46);
    assert(launch_sequence("st", kLaunchItem) == 100 && launch_sequence("st", kLaunchSmallItem) == 101);
    assert(launch_sequence("st", kLaunchHeart) == 103 && launch_sequence("st", kLaunchGem) == 106);
    assert(launch_jingle_ms(32000LL * 2 * 1308 / 1000, 32000, 2) == 1308);
    assert(launch_jingle_ms(32000LL * 2 * 3300 / 1000, 32000, 2) == 3300);  // the gem, whole
    assert(launch_jingle_ms(32000LL * 2 * 10, 32000, 2) == 4500);
    assert(launch_jingle_ms(0, 32000, 2) == 0);
    std::printf("launcher ux ok\n");
}
