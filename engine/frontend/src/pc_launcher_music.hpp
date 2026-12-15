#pragma once
#include <SDL3/SDL.h>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <vector>
#include "launcher_ux_logic.hpp"
namespace ntr::launcher {
// The home screen's music, per game: a track made in a background thread from
// the player's own ROM and cached as a WAV in player data (title_music.hpp),
// or the player's own 16 bit WAV. Old fades out over 0.25 s, new in over
// 0.60 s; a 300 ms settle before rendering so scrolling tracks abandons the
// ones passed, and renders cancel when the want changes. No ROM, off, or any
// failure: silence, with a status the options help can say honestly. Short
// sounds are rendered in memory only and never written down.
class Music {
public:
    enum class Status { None, Making, On, Failed };
    struct Want {
        std::string key;  // game + choice; the same key again is a no-op
        std::filesystem::path rom, cache, file;
        int track = -1;   // a sequence number, when file is empty
        bool enabled = false;
    };
    ~Music();
    void ensure(const Want& want);
    void set_volume(double gain);  // quadratic gain from launcher_ux::volume_gain
    Status status() const { return status_.load(); }
    // Before a game spawns: silence now, and no late render or jingle can
    // resurrect (the generation gate). ensure() on return starts it again.
    void stop();
    void trigger_puzzle();                    // provisional archive 0 entry 1
    void trigger_nav(std::filesystem::path ph_rom);  // provisional fairy candidate, PH archive 0 entry 29
private:
    static void SDLCALL callback(void* self, SDL_AudioStream* stream, int additional, int total);
    void open_stream();
    void load(Want want, uint64_t generation);
    void shot(std::filesystem::path rom, int entry, double gain);
    std::mutex lock_;
    std::string key_;
    std::filesystem::path rom_;
    std::vector<int16_t> samples_, shot_;
    size_t at_ = 0, loop_ = 0, shot_at_ = 0;
    double gain_ = 0, target_ = 0, volume_ = .64, shot_gain_ = 1;
    launcher_ux::ShotGate gate_, shot_gate_;
    std::atomic<Status> status_{Status::None};
    SDL_AudioStream* stream_ = nullptr;
};
}  // namespace ntr::launcher
