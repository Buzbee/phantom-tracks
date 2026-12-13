# The button and key icons (frontend/src/button_icons.cpp): its source and the icon font's data (Kenney's Input Prompts,
# CC0: frontend/res/fonts/KenneyInputPrompts.ttf), for the game libraries, the programs and the tests that draw them.
#   include(${NTR_ENGINE_DIR}/cmake/ButtonIcons.cmake)
#   ntr_button_icons(MY_ICONS_SRC)   ->  add_executable(... ${MY_ICONS_SRC})
set(NTR_BUTTON_ICONS_ENGINE ${CMAKE_CURRENT_LIST_DIR}/..)
function(ntr_button_icons out_var)
  set(font ${NTR_BUTTON_ICONS_ENGINE}/frontend/res/fonts/KenneyInputPrompts.ttf)
  set(embed ${NTR_BUTTON_ICONS_ENGINE}/cmake/EmbedFont.cmake)
  set(data ${CMAKE_CURRENT_BINARY_DIR}/button_icons_data_${out_var}.cpp)
  add_custom_command(
    OUTPUT ${data}
    COMMAND ${CMAKE_COMMAND} -D INPUT=${font} -D OUTPUT=${data} -D NS=ntr_icons -P ${embed}
    DEPENDS ${font} ${embed}
    COMMENT "Embedding the button icons (KenneyInputPrompts.ttf)"
    VERBATIM)
  set(${out_var} ${NTR_BUTTON_ICONS_ENGINE}/frontend/src/button_icons.cpp ${data} PARENT_SCOPE)
endfunction()
