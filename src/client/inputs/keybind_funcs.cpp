#include <SDL3/SDL_stdinc.h>
#include <cstdint>
#include <algorithm>
#include <cmath>

#include "inputs/keybind_funcs.hpp"
#include "inputs/inputs.hpp"

#include "main.hpp"
#include "map.hpp"

#include "agents.hpp"
#include "player.hpp"
#include "renderring/render_agent.hpp"

#include "utils/logger.hpp"
#include "utils/coordinates.hpp"

#include "settings/main.hpp"

// Reloading settings
#include "callback_functions.hpp"

// Helper functions
bool update_selected_tile() {
    MapTile* selected_tile = MAIN_MAP->get_tile(TILE_SELECTION);
    if (selected_tile == nullptr) {
        LOG(LogLevel::Warning, "Tile (%d, %d) returned nullptr", TILE_SELECTION.x, TILE_SELECTION.y);
        return false;
    }
    WindowCoords window_coords = selected_tile->coords.to_window_coords();
    MAIN_RENDER_AGENT->bezier("td:animation:camera", Animations::Bezier(&CAMERA.x, &CAMERA.y, window_coords.x, window_coords.y,
        SETTINGS["camera_bezier_p1"].get<float>(), SETTINGS["camera_bezier_p2"].get<float>(), SETTINGS["camera_speed"].get<int>()));
    return true;
}


// Keybind funcs
namespace TDKeybind {
    void tile_selection_up() {
        if (TILE_SELECTION.y > 0) {
            TILE_SELECTION.y--;
            bool update_status = update_selected_tile();
            MAIN_RENDER_AGENT->set_dirty(update_status);
        }
    }
    void tile_selection_down() {
        MapTile* tile = MAIN_MAP->get_tile({TILE_SELECTION.x, TILE_SELECTION.y+1}, true);
        if (tile)
            if (tile->base_index != 0 || tile->top_index != 0) {
                TILE_SELECTION.y++;
                bool update_status = update_selected_tile();
                MAIN_RENDER_AGENT->set_dirty(update_status);
            }
    }
    void tile_selection_left() {
        if (TILE_SELECTION.x > 0) {
            TILE_SELECTION.x--;
            bool update_status = update_selected_tile();
            MAIN_RENDER_AGENT->set_dirty(update_status);
        }
    }
    void tile_selection_right() {
        MapTile* tile = MAIN_MAP->get_tile({TILE_SELECTION.x+1, TILE_SELECTION.y}, true);
        if (tile)
            if (tile->base_index != 0 || tile->top_index != 0) {
                TILE_SELECTION.x++;
                bool update_status = update_selected_tile();
                MAIN_RENDER_AGENT->set_dirty(update_status);
            }
    }

    // tmp //
    void reload() {
        LOG(LogLevel::Info, "Reloading Settings...");
        load_settings();
    }
    void next_round() {
        ROUND++;
    }
    void spawn_lumberjack() {
        MAIN_MAP->players[CURRENT_PLAYER]->actor_handler->spawn_actor("td:industrial_lumberjack", TILE_SELECTION);
    }
}