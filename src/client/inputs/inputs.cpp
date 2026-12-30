#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_scancode.h>
#include <SDL3/SDL_mouse.h>
//#include <SDL3/touch.h>
//#include <SDL3/SDL_gamepad.h>
#include <string>
#include <vector>
#include <filesystem>
#include <toml.hpp>

#include "utils/logger.hpp"

#include "main.hpp"

#include "settings/main.hpp"
#include "settings/debug.hpp"
#include "settings/locations.hpp"

#include "inputs/inputs.hpp"
#include "inputs/keybinds.hpp"


InputHandler::InputHandler() {
    load_keybinds(LOCATIONS.MainDirs.config_dir.get<std::filesystem::path>() / "keybinds.toml");
}

InputHandler::~InputHandler() {

}

bool InputHandler::load_keybinds(const std::filesystem::path& filename) {
    toml::value file;
    try {
        file = toml::parse(filename);
    } catch (const toml::syntax_error& err) {
        LOG(LogLevel::Error, "Could not load toml file \"%s\": %s", filename.u8string().c_str(), err.what());
        return false;
    }

    for (size_t i = 0; i < keybind_constructors_count; i++) {
        Keybind& constructor = keybind_constructors[i];
        SDL_Scancode scancode;

        try {
            std::string keyname = toml::find<std::string>(file, constructor.category, constructor.id);
            scancode = SDL_GetScancodeFromName(keyname.c_str()); // TODO: make own SDL_Scancode <-> string mapping
        } catch (const toml::exception& err) {
            LOG(LogLevel::Warning, "Key %s not found in section %s", constructor.id.c_str(), constructor.category.c_str());
            scancode = constructor.scancode;
        }

        keybinds[i] = {constructor.category, constructor.id, constructor.label, scancode, constructor.function, constructor.delay, constructor.initial_delay};
    }
    return true;
}

bool InputHandler::update(SDL_Event* event) {
    if (SETTINGS.Input.input_mode.get<int>() == 0) {
        if (event->type == SDL_EVENT_KEY_DOWN) {
            if (keyboard_state[event->key.scancode] == 0)
                keyboard_state[event->key.scancode] = -2;
        }
        if (event->type == SDL_EVENT_KEY_UP) {
            keyboard_state[event->key.scancode] = 0;
        }
        return true;
    }
    return false;
}

bool InputHandler::process() {
    if (!(TICKS % SETTINGS.Ticking.input_tick_rate.get<int>() == 0)) return true;

    if (MODE == 1) {
        if (SETTINGS.Input.input_mode.get<int>() == 0) {
            return process_game_keyboard();
        }
    }
    return false;
}

bool InputHandler::process_game_keyboard() {
    for (size_t i = 0; i < keybind_count; i++) {
        Keybind& keybind = keybinds[i];
        int8_t& state = keyboard_state[keybind.scancode];
        if (state == -2) { // inital press
            keybind.function();
            if (keybind.initial_delay != -1)
                state = -keybind.initial_delay-2;
            else if (keybind.delay >= 0)
                state = keybind.delay+1;
            else
                state = -1;
        } else if (state == 1) { // held down
            keybind.function();
            state = keybind.delay+1;
        } else if (state > 1) { // normal delay
            state--;
        } else if (state < -2) {// initial delay
            state++;
            if (state >= -2)
                state = 1;
        }
    }
    return true;
}