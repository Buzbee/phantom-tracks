// Developer warp for Spirit Tracks (--dev or --warp only; the same interface as ph_warp.hpp). An "armed"
// destination: the next scene change the game asks for (a door, stairs, a map's edge, boarding the train) goes there
// instead, so the game's own transition loads the place.
//
// Every scene change goes through UnkStruct_027e09a4::func_ov001_020b6924(const EntranceInfo* next, bool) (the
// request), which calls the loader func_ov001_020b6758 with the same EntranceInfo; the first load of a game mode calls
// the loader directly. Both are hooked (hooks.txt: st_warp_scene_request, st_warp_scene_load) and rewrite the
// EntranceInfo in r1 while a warp is armed. The method and the EntranceInfo layout are LinkFarore's
// (PH-PC-Recomp runtime/src/st_warp.c, GPL-2.0-or-later), the names zeldaret/st's
// (include/Unknown/UnkStruct_027e09a4.hpp; include/Course/Course.hpp for the scenes).
//
// EntranceInfo (0x14 bytes): +0x00 s32 scene, +0x0A u8 room (0xFF: the scene's default), +0x0B u8 spawn,
// +0x0C bool cutscene, +0x0E u8 cutscene index (0xFF: none).
//
// Not ported: the reference's immediate "goto" (a guest call of the door's warp handler from the adventure update),
// which needs a call into recompiled code from a hook; docs/st_assist_triage.md.
#pragma once

#include <cstdint>
#include <functional>
#include <string>

struct NtrCpu;

namespace st::warp {

constexpr int kCourseCount = 0x79;  // (st::kSceneCount: every scene of include/Course/Course.hpp)

// A scene's internal name ("f_htown"); nullptr if out of range. The label is the same until the list is curated.
const char* course_name(int course);
const char* course_label(int course);
// A scene from a number or an internal name ("41", "f_htown"); -1 if neither.
int parse_course(const std::string& text);

// Once a frame (game thread): reads where Link is (the current EntranceInfo, st_hooks.hpp kSceneState).
void frame(const std::function<uint32_t(uint32_t)>& peek32);
int current_course();  // -1: none (title, file select)
int current_map();     // the room

// "scene 41 f_htown  room 0", or "scene: none".
std::string where_text();

// The destination for the next scene change: scene, room, spawn.
void arm(int course, int map, int entrance);
void disarm();
bool armed();
std::string armed_text();  // "warp armed: ... (take any exit)", empty if none

// The fields of an EntranceInfo a warp changes.
struct Entrance {
    int32_t scene = 0;
    uint8_t room = 0, spawn = 0;
    uint8_t cutscene = 0, cutscene_index = 0xFF;
};
// The hooks' work, apart from guest memory: while a warp is armed and Link is in a scene, changes `e` to the
// destination (no cutscene) and returns true. `load`: the loader's hook, after which the warp is spent (the request
// before it, if there was one, was rewritten too and left it armed).
bool rewrite(Entrance& e, bool load);
// From the hooks: rewrites the EntranceInfo at guest address `entrance` (the request's or loader's r1).
bool take(NtrCpu* c, uint32_t entrance, bool load);

}  // namespace st::warp
