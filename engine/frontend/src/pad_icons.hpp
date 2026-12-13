// The icons of a controller's buttons (button_icons.hpp), by what kind of controller it is and the letters printed on it,
// as SDL knows them. Inline: for the programs with SDL (the tests link none).
#pragma once

#include <SDL3/SDL.h>

#include <string>

#include "button_icons.hpp"

namespace ntr::icons {

// Xbox's for every controller that is not a PlayStation or a Nintendo one (the Steam Deck's and most phones' pads are
// labelled that way; no controller: as the bindings start).
inline Family pad_family(SDL_Gamepad* pad) {
    switch (pad ? SDL_GetGamepadType(pad) : SDL_GAMEPAD_TYPE_UNKNOWN) {
        case SDL_GAMEPAD_TYPE_PS3:
        case SDL_GAMEPAD_TYPE_PS4:
        case SDL_GAMEPAD_TYPE_PS5: return Family::PlayStation;
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
        case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return Family::Nintendo;
        default: return Family::Xbox;
    }
}

// A button of `pad` (an SDL_GamepadButton); "" without an icon.
inline std::string button_icon(SDL_Gamepad* pad, int button) {
    const bool is_face = button >= SDL_GAMEPAD_BUTTON_SOUTH && button <= SDL_GAMEPAD_BUTTON_NORTH;
    const int face = pad && is_face ? int(SDL_GetGamepadButtonLabel(pad, SDL_GamepadButton(button))) : 0;
    return button_icon(pad_family(pad), button, face);
}

}  // namespace ntr::icons
