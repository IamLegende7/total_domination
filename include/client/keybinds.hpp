#pragma once

#include <SDL3/SDL_stdinc.h>
#include <vector>

#include "mods/functions.hpp"

struct Keybind {
    Sint8 initial_delay;
    Sint8 delay;
    std::vector<FunctionCall> functions;
    Sint8 state = 0;
    bool down = false;
    bool initial = true;
};