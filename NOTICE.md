# Notices

Phantom Tracks is native PC and Android ports of *The Legend of Zelda: Phantom Hourglass* and *The Legend of Zelda:
Spirit Tracks* (Nintendo DS) by static recompilation. It contains **no** game code or data: each game is recompiled on
your own device from your own copy of the ROM. Both games are © Nintendo. This project is not affiliated with or
endorsed by Nintendo.

The whole program is GPL-3.0 (`LICENSE`). Each game's full list of where its code comes from is in its own file:
[`games/ph/NOTICE.md`](games/ph/NOTICE.md) and [`games/st/NOTICE.md`](games/st/NOTICE.md). The parts below are shared
by both games and came in with the port of features from PH-PC-Recomp.

| Part | Origin | Licence |
|---|---|---|
| `engine/third_party/texfilter/texfilter.c`, `texfilter.h` (the 3D texture filters: the enlargement on the CPU, the see-through outline handling) | [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/texfilter.c`, commit 4797c2a), changed for melonDS's texel format | GPL-2.0-or-later |
| `texfilter_changing()` in `texfilter.c` (textures that keep changing stay at their size) and the texture cache's use of the filters (`engine/third_party/CMakeLists.txt`: animated and soft see-through textures drawn smoothed) | [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/gl3d.c`, commit 4797c2a) | GPL-2.0-or-later |
| The xBR filter inside `texfilter.c` (`xbr_scale`) | written in C by LinkFarore from Hyllian's xBR-lv2 shader | MIT (notice at the top of `texfilter.c`) |
| `engine/third_party/hqx/` (HQ2x, HQ3x, HQ4x) | [hqx](https://github.com/grom358/hqx) by Maxim Stepin and Cameron Zemek, with PH-PC-Recomp's changes (`engine/third_party/hqx/README.md`) | LGPL-2.1-or-later (`engine/third_party/hqx/COPYING`) |
| `games/st/frontend/src/st_warp.cpp`, `st_warp.hpp` and its hooks in `st_dev.cpp` (the developer warp: the scene request and loader, the `EntranceInfo` fields) | the method and addresses of [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/st_warp.c`, `recomp/hle_st.txt`); names from [zeldaret/st](https://github.com/zeldaret/st) | GPL-2.0-or-later |
| The Sea camera setting's inverted turn (`games/ph/frontend/src/ph_boat.cpp`, `Boat::set_invert_view`) | the setting's behaviour, from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`, `sea_frame`'s `g_sea_cam_invert`, commit 4797c2a) | GPL-2.0-or-later |
| Faster sailing and the rumble when Link is hurt or the cannon fires (`games/ph/frontend/src/ph_assist.hpp`; `poke32` in `engine/runtime/src/runtime.cpp`) | the method, the thresholds, the strengths and the USA release's addresses from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`: `sail_boost`, `sea_cannon`'s pulse; `runtime/src/frontend_sdl.c`: `rumble_frame`; commit 4797c2a) | GPL-2.0-or-later |
| The free camera (`games/ph/frontend/src/ph_freecam.hpp`, `ph_freecam.cpp`) and the recompiler's `after` hook kind it runs from (`engine/recompiler`) | the method, the limits and the USA release's addresses from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`: `hle_camera_update`, `free_cam_frame`, `camera`; `recomp/hle.txt`'s wrap of `ov000:02087040`; commit 4797c2a) | GPL-2.0-or-later |
| The action prompt and map objects (`games/ph/frontend/src/ph_prompt.hpp`, `ph_prompt.cpp`, `ph_mapobj.hpp`, `ph_mapobj.cpp`) | the method, the verbs, reaches and scores, the map file layout and the USA release's addresses from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`: `choose_target`, `actor_verb`, `map_verb`, `project`; `runtime/src/mapobj.c`; `runtime/src/romfs.c`: `lz10_decode`, `narc_member`; commit 4797c2a) | GPL-2.0-or-later |
| The Mercay number sign's Read prompt and the drawing panel's guide (`games/ph/frontend/src/main.cpp`, `ph_prompt.hpp` `kNumberSign`) | map object type 148 and touch-screen mode 54 from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`: `map_verb`, `draw_scene_now`; `runtime/src/single.c`: `draw_surface_pen`; commit 4797c2a) | GPL-2.0-or-later |
| Closing a map the player opened in a conversation with B or A (`games/ph/frontend/src/ph_assist.hpp`, `MapInTalk`; `engine_a_on_top` in `engine/runtime/src/runtime.cpp`) | the behaviour and the method (the player's map key, then the map coming down, within 90 frames, in a conversation; a tap on the back arrow) from PH-PC-Recomp by LinkFarore (`runtime/src/assist.c`, the map opened in a conversation in `assist_frame`, commit 4797c2a) | GPL-2.0-or-later |

GPL-2.0-or-later, LGPL-2.1-or-later and MIT code may be combined in a GPL-3.0 program; each file keeps its own notice.
[`docs/st_assist_triage.md`](docs/st_assist_triage.md) records what was and was not taken from PH-PC-Recomp's Spirit
Tracks layer.
