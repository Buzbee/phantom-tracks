// Each game's home-screen tracks: sequence numbers in its own sound archive, title theme first, then the
// looping tracks longer than half a minute, each tune once. Shared here so both
// launchers offer the same choice. No audio and no names: the music is made from the player's own ROM.
#pragma once
#include <string>
#include <vector>
namespace ntr::launcher_tracks {
inline const std::vector<int>& tracks(const std::string& game) {
    static const std::vector<int> kTracks[2] = {{1, 9, 11, 13, 14, 20, 22, 27, 30, 31, 32, 34, 36, 37, 39, 48, 50, 52, 63, 71, 77, 78, 79, 88, 101,
     102, 103, 105, 106, 107, 110, 167, 174, 178, 197, 204, 205, 206, 208, 209, 212, 213, 223, 225, 233},
     {160, 3, 6, 10, 11, 12, 13, 15, 16, 17, 18, 19, 21, 22, 23, 24, 27, 29, 31, 33, 35, 37, 39, 41, 42, 44,
     46, 48, 50, 52, 55, 56, 58, 59, 61, 64, 65, 66, 70, 74, 76, 77, 79, 80, 81, 82, 83, 84, 85, 87, 88, 89,
     90, 91, 92, 93, 94, 95, 96, 98, 99, 164, 181, 193, 230, 256, 258, 262, 272, 277, 278, 289, 351, 352,
     353}};
    return kTracks[game == "st" ? 1 : 0];
}
}  // namespace ntr::launcher_tracks
