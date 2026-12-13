# ntr_texfilter: the 3D texture filters (xBR 2x-4x, HQ2x-4x) run on the CPU, once per texture (texfilter.h). Built
# whether or not the game is (FFCC_BUILD_GAME), so its unit test always builds. texfilter.c: GPL-2.0-or-later (from
# PH-PC-Recomp) with Hyllian's xBR (MIT, notice in the file); ../hqx: LGPL-2.1-or-later (../hqx/COPYING).
add_library(ntr_texfilter STATIC texfilter.c texfilter_hq2.c texfilter_hq3.c texfilter_hq4.c)
target_include_directories(ntr_texfilter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
set_target_properties(ntr_texfilter PROPERTIES POSITION_INDEPENDENT_CODE ON C_STANDARD 99)
# (the vendored hqx files are left as they are: no warnings from them)
if(MSVC)
  set_source_files_properties(texfilter_hq2.c texfilter_hq3.c texfilter_hq4.c PROPERTIES COMPILE_OPTIONS "/W0")
else()
  set_source_files_properties(texfilter_hq2.c texfilter_hq3.c texfilter_hq4.c PROPERTIES COMPILE_OPTIONS "-w")
  if(NOT WIN32)
    target_link_libraries(ntr_texfilter PUBLIC m)
  endif()
endif()
