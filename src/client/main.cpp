#define SDL_MAIN_USE_CALLBACKS

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_shadercross/SDL_shadercross.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <cmath>
#include <string>
#include <filesystem>
#include <cstdint>

#include "callback_functions.hpp"

#include "main.hpp"
#include "map.hpp"
#include "player.hpp"
#include "agents.hpp"

#include "inputs/inputs.hpp"

#include "renderring/shaders.hpp"

#include "utils/logger.hpp"
#include "utils/coordinates.hpp"

#include "settings/debug.hpp"
#include "settings/main.hpp"
#include "settings/render.hpp"


SDL_AppResult SDL_AppIterate(void* appState) {
    static Uint32 last_time = SDL_GetTicks();
    static int ms_per_tick = 1000 / SETTINGS["tick_rate"].get<int>();
    static int ms_per_frame = 1000 / SETTINGS["max_frame_rate"].get<int>();
    static int ms_per_animation_frame = 1000 / SETTINGS["animation_frame_rate"].get<int>();
    static int accumulator_tick = 0;
    static int accumulator_animation_frame = 0;
    static int tick_count = 0; // Counting ticks/frames each second for FPS/tick rate calulations
    static int frame_count = 0;
    static int elapsed_time_tick_rate = 0;
    static int elapsed_time_frame_rate = 0;

    static int last_round = ROUND;

    Uint32 current_time = SDL_GetTicks();
    int delta_time = current_time - last_time;
    last_time = current_time;
    accumulator_tick += delta_time;
    accumulator_animation_frame += delta_time;


    // Calulating FPS & tick rate
    elapsed_time_tick_rate += delta_time;
    elapsed_time_frame_rate += delta_time;

    if (elapsed_time_tick_rate >= 1000) {
        int last_tick_rate = ACTUAL_TICK_RATE;
        ACTUAL_TICK_RATE = (tick_count*1000.0f / elapsed_time_tick_rate);
        //LOG(LogLevel::Debug, "TPS is %d: %d*1000 / %d",
        //    (int)(std::round(ACTUAL_TICK_RATE-0.5)), tick_count, elapsed_time_tick_rate);
        if (DEBUG["show_tps"].get<bool>()) {
            if (last_tick_rate != ACTUAL_TICK_RATE) {
                Widgets::Text* tps_text = dynamic_cast<Widgets::Text*>(MAIN_RENDER_AGENT->get_widget("widget:combat:tps_view"));
                if (tps_text != nullptr)
                    tps_text->update_text("TPS: "+std::to_string((int)(std::round(ACTUAL_TICK_RATE-0.5))));
                MAIN_RENDER_AGENT->set_dirty();
            }
        }
        tick_count = 0;
        elapsed_time_tick_rate = 0;
    }

    if (elapsed_time_frame_rate >= 1000) {
        int last_frame_rate = ACTUAL_FRAME_RATE;
        ACTUAL_FRAME_RATE = (frame_count*1000.0f / elapsed_time_frame_rate);
        //LOG(LogLevel::Debug, "FPS is %d: %d*1000 / %d",
        //    (int)(std::round(ACTUAL_FRAME_RATE-0.5)), frame_count, elapsed_time_frame_rate);
        if (DEBUG["show_fps"].get<bool>()) {
            if (last_frame_rate != ACTUAL_FRAME_RATE) {
                Widgets::Text* fps_text = dynamic_cast<Widgets::Text*>(MAIN_RENDER_AGENT->get_widget("widget:combat:fps_view"));
                if (fps_text != nullptr)
                    fps_text->update_text("FPS: "+std::to_string((int)(std::round(ACTUAL_FRAME_RATE-0.5))));
                MAIN_RENDER_AGENT->set_dirty();
            }
        }
        frame_count = 0;
        elapsed_time_frame_rate = 0;
    }

    // Processing
    while (accumulator_tick >= ms_per_tick) {
        if (DEBUG["all_debug_logs"].get<bool>()) LOG(LogLevel::Debug, "Current tick = %d", TICKS);

        if (MODE == 0) {
            const std::string force_load_map_str = DEBUG["force_load_map"].get<std::filesystem::path>().u8string();
            if (force_load_map_str == "none") {
                // Main Menu UI logic
            } else {
                // map loading:
                // TODO: move to dedicated function
                Widgets::Pages* root_widget = dynamic_cast<Widgets::Pages*>(MAIN_RENDER_AGENT->get_widget("widget:root"));
                if (root_widget) {
                    root_widget->switch_page("page:combat");
                }
                root_widget->set_zoom(5);

                MAIN_MAP = new Map(DEBUG["force_load_map"].get<std::filesystem::path>());
                static_cast<Widgets::MapView*>(MAIN_RENDER_AGENT->get_widget("widget:combat:map_view"))->set_map(MAIN_MAP);

                MAIN_MAP->players.push_back(std::make_unique<Player>(MAIN_MAP, 0, "Developer",                   "td:human", SDL_Color{0, 255, 255, 255}));
                MAIN_MAP->players.push_back(std::make_unique<Player>(MAIN_MAP, 1, "Computer "+std::to_string(1), "td:human", SDL_Color{255, 0, 0,   255}));
                CURRENT_PLAYER = 0;
                THIS_PLAYER = 0;
                
                //-// MAP LOADING //-//
                LOG(LogLevel::Info, "Loading map \"%s\"", replace_locations(DEBUG["force_load_map"].get<std::filesystem::path>()).u8string().c_str());
                Uint64 load_start_time = SDL_GetPerformanceCounter();
                Uint64 preformance_frequency = SDL_GetPerformanceFrequency();

                MAIN_MAP->load_actors();

                // Load Initial chunks
                std::vector<ChunkCoords> initial_chunks;
                if (SETTINGS["loading_type"].get<int>() == 0) {
                    for (Uint32 y = 0; y < MAIN_MAP->rows; ++y) {
                        for (Uint32 x = 0; x < MAIN_MAP->cols; ++x) {
                            initial_chunks.push_back({x, y});
                        }
                    }
                } else if (SETTINGS["loading_type"].get<int>() == 1) {

                }
                MAIN_MAP->load_chunks(initial_chunks);

                Uint64 elapsed_ticks = SDL_GetPerformanceCounter() - load_start_time;
                double elapsed_ms = (elapsed_ticks / (double)preformance_frequency) * 1000.0;
                LOG(LogLevel::Info, "Loaded Map \"%s\" in %f ms", MAIN_MAP->name.c_str(), elapsed_ms);

                CAMERA.zoom = SETTINGS["initial_camera_zoom"].get<int>();
                if (DEBUG["show_fps"].get<bool>()) {
                    Widgets::Text* fps_text = dynamic_cast<Widgets::Text*>(MAIN_RENDER_AGENT->get_widget("widget:combat:fps_view"));
                    if (fps_text)
                        fps_text->set_text("FPS: --", "def_font", {255, 255, 255, 255}, false);
                }
                if (DEBUG["show_tps"].get<bool>()) {
                    Widgets::Text* tps_text = dynamic_cast<Widgets::Text*>(MAIN_RENDER_AGENT->get_widget("widget:combat:tps_view"));
                    if (tps_text)
                        tps_text->set_text("TPS: --", "def_font", {255, 255, 255, 255}, false);
                }
                
                if ((SETTINGS["input_mode"].get<int>() == 0) || (SETTINGS["input_mode"].get<int>() == 4)) {
                    MAIN_RENDER_AGENT->render(CAMERA.zoom, CAMERA.x, CAMERA.y, true, RENDER_SETTINGS["resolution"].get<int>()); // TODO: remove
                    // Change to palace actor pos
                    TILE_SELECTION = {0, 0};
                    MapTile* selected_tile = MAIN_MAP->get_tile(TILE_SELECTION);
                    if (selected_tile == nullptr) {
                        LOG(LogLevel::Warning, "Tile (%d, %d) returned nullptr", TILE_SELECTION.x, TILE_SELECTION.y);
                        return SDL_APP_FAILURE;
                    }
                    WindowCoords window_coords = selected_tile->coords.to_window_coords();
                    CAMERA.x = window_coords.x;
                    CAMERA.y = window_coords.y;
                }

                ROUND = 0;
                last_round = 0;

                MAIN_RENDER_AGENT->set_dirty();
                MODE = 1;

                if (!std::filesystem::exists(replace_locations(DEBUG["force_load_map"].get<std::filesystem::path>().parent_path() / std::filesystem::path(DEBUG["force_load_map"].get<std::filesystem::path>().stem().u8string()+".iff"))))
                    MAIN_MAP->save(DEBUG["force_load_map"].get<std::filesystem::path>().parent_path() / std::filesystem::path(DEBUG["force_load_map"].get<std::filesystem::path>().stem().u8string()+".iff"));
            }
        } else if (MODE == 1) {
            if (ROUND != last_round) {
                LOG(LogLevel::Debug, "Current round is %d.", ROUND);
                MAIN_MAP->players[CURRENT_PLAYER]->actor_handler->round();
                last_round = ROUND;
            }
        }
        INPUTS->process();

        tick_count++;
        accumulator_tick -= ms_per_tick;
        TICKS++;
        if (TICKS >= 20) TICKS = 0;
    }

    bool new_animation_frame = false;
    while (accumulator_animation_frame >= ms_per_animation_frame) {
        CURRENT_ANIMATION_FRAME += 1;
        if (CURRENT_ANIMATION_FRAME >= animation_frames_count)
            CURRENT_ANIMATION_FRAME -= animation_frames_count;
        if (DEBUG["all_debug_logs"].get<bool>()) LOG(LogLevel::Debug, "Current animation frame = %d", CURRENT_ANIMATION_FRAME);
        new_animation_frame = true;
        accumulator_animation_frame -= ms_per_animation_frame;
    }

    // Renderring
    if (MODE == 0) {
        // TODO
    } else if (MODE == 1) {
        bool changed_main = MAIN_RENDER_AGENT->render(CAMERA.zoom, CAMERA.x, CAMERA.y, true, RENDER_SETTINGS["resolution"].get<int>());
        if (changed_main || new_animation_frame) {
            MAIN_RENDER_AGENT->render_target();
        }
        SDL_RenderPresent(RENDERER);
    }
    frame_count++;

    int elapsed_time = SDL_GetTicks() - current_time;
    if (elapsed_time < ms_per_frame) {
        SDL_Delay(ms_per_frame - elapsed_time);
    }

    return SDL_APP_CONTINUE;
}


SDL_AppResult SDL_AppEvent(void* appState, SDL_Event* event) {
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_WINDOW_RESIZED) {
        SCREEN_WIDTH = event->window.data1;
        SCREEN_HEIGHT = event->window.data2;
        if (RENDER_SETTINGS["render_mode"].get<int>() == 1)
            SDL_SetRenderViewport(RENDERER, NULL);

        if (CURRENT_RENDER_STATE == 1) {
            CRTEffectUniforms uniforms;
            SDL_zero(uniforms);
            LOG(LogLevel::Debug, "Window Width: %d, Height: %d", SCREEN_WIDTH, SCREEN_HEIGHT);
            uniforms.texture_width = std::ceil(SCREEN_WIDTH/RENDER_SETTINGS["resolution"].get<int>());
            uniforms.texture_height = std::ceil(SCREEN_HEIGHT/RENDER_SETTINGS["resolution"].get<int>());
            if (!SDL_SetGPURenderStateFragmentUniforms(RENDER_STATES[CURRENT_RENDER_STATE].state, 0, &uniforms, sizeof(uniforms))) {
                SDL_Log("Couldn't set uniform data: %s", SDL_GetError());
                CURRENT_RENDER_STATE = 0;
            }
        }
        MAIN_RENDER_AGENT->set_dirty();
    }
    INPUTS->update(event);

    return SDL_APP_CONTINUE;
}


// From init.cpp
SDL_AppResult SDL_AppInit(void** appState, int argc, char** argv) {
    return init(appState, argc, argv);
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
    quit(appstate, result);
}

