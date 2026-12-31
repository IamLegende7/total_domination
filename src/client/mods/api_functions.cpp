#include <sol/sol.hpp>
#include <string>
#include <filesystem>
#include <tuple>

#include "mods/mods.hpp"

#include "registry.hpp"
#include "map.hpp"
#include "player.hpp"
#include "agents.hpp"
#include "main.hpp"

#include "utils/logger.hpp"
#include "utils/json.hpp"

#include "settings/main.hpp"
#include "settings/locations.hpp"

#include "renderring/render_agent.hpp"

namespace ModAPI {
    std::tuple<int, int> widgets_map_view_get_selected(const std::string& /*widget_id*/) {
        return std::make_tuple<int, int>(TILE_SELECTION.x, TILE_SELECTION.y);
    };

    int widgets_map_view_set_selected(const std::string& /*widget_id*/, int x, int y) {
        if (x < 0 || y < 0)
            return 1;
        MapTile* tile = MAIN_MAP->get_tile({static_cast<Uint32>(x), static_cast<Uint32>(y)}, true);
        if (!tile)
            return 1;
        TILE_SELECTION.x = x;
        TILE_SELECTION.y = y;

        WindowCoords window_coords = tile->coords.to_window_coords();
        window_coords.y -= texy*(tile->height-1);
        MAIN_RENDER_AGENT->bezier("td:animation:camera", Animations::Bezier(&CAMERA.x, &CAMERA.y, window_coords.x, window_coords.y,
        SETTINGS.Input.camera_bezier_p1.get<float>(), SETTINGS.Input.camera_bezier_p2.get<float>(), SETTINGS.Input.camera_speed.get<int>()));

        return 0;
    };

    void next_round() { // TODO: move to shared (ROUND is currently only on the client)
        ROUND++;
    };
}