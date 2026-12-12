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
| `games/st/frontend/src/st_warp.cpp`, `st_warp.hpp` and its hooks in `st_dev.cpp` (the developer warp: the scene request and loader, the `EntranceInfo` fields; its "Go now": the warp handler called from the adventure update, `st_warp_adv_update`) | the method and addresses of [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/st_warp.c`, `recomp/hle_st.txt`; `st_goto` and `hle_st_adv_update` in `runtime/src/assist_st.c`, commit 4797c2a); names from [zeldaret/st](https://github.com/zeldaret/st) | GPL-2.0-or-later |
| The story view (`engine/frontend/src/layout.hpp`, `compute_story_views`; Phantom Hourglass's `story_now` in `games/ph/frontend/src/main.cpp`: Niko's picture story framed on black, the narration's band under it) | the layout and the band's rows from [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/single.c`, `place_story` and `ph_story`, commit 4797c2a), rewritten for this program's presenter | GPL-2.0-or-later |
| The text that names the player's controls ("Button names in text": `engine/frontend/src/bmg_text.cpp`, `bmg_text.hpp`; `games/ph/frontend/src/ph_dialogue.cpp`, `ph_dialogue.hpp`, `ph_dialogue_rules.cpp`; the `BMGGroups::Load` and `BMGFileInfo::GetEntryINF1` hooks in `games/ph/frontend/config/azee/hooks.txt` and `azep/hooks.txt`) | the rules format and parser, the page CRC, the line layout and the BMG rebuild, the message records' layout and the two hooks from PH-PC-Recomp by LinkFarore (`runtime/src/dialogue.c`, `runtime/data/dialogue.txt`'s pages and CRCs, `recomp/hle.txt`, commit 4797c2a); the replacement wording is this program's own | GPL-2.0-or-later |
| Port memory (`NTR_PORT_MEM_BASE` in `engine/runtime/include/ntr/recomp.h`, its pages in `engine/runtime/src/runtime.cpp`: 4 MB at 0x0B000000 for the port's own guest data, kept in save states) | the idea of a guest region of the port's own for rebuilt game files, from PH-PC-Recomp by LinkFarore (`runtime/src/dialogue.c`, commit 4797c2a) | GPL-2.0-or-later |
| Spirit Tracks's text that names the player's controls ("Button names in text": `games/st/frontend/src/st_dialogue.cpp`, `st_dialogue.hpp`, `st_dialogue_rules.cpp`; the `func_ov000_02067568` hook in `games/st/frontend/config/bkie`, `bkip` and `bkip1` `hooks.txt`; `page_crcs` in `engine/frontend/src/bmg_text.cpp`) | the method (a message's INF1 entry pointed at a rewritten copy, read as the game looks it up) and the hook from [PH-PC-Recomp](https://github.com/LinkFarore/PH-PC-Recomp) by LinkFarore (`runtime/src/dialogue.c`'s Spirit Tracks part, `st_patch` and `hle_st_bmg_entry`; `recomp/hle_st.txt`; commit 4797c2a); the INF1 groups' names from [zeldaret/st](https://github.com/zeldaret/st) | GPL-2.0-or-later |

GPL-2.0-or-later, LGPL-2.1-or-later and MIT code may be combined in a GPL-3.0 program; each file keeps its own notice.
[`docs/st_assist_triage.md`](docs/st_assist_triage.md) records what was and was not taken from PH-PC-Recomp's Spirit
Tracks layer.
