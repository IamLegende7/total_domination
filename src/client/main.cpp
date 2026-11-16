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
#include "map_wrapper.hpp"
#include "player.hpp"
#include "inputs/inputs.hpp"
#include "agents.hpp"
#include "renderring/shaders.hpp"
#include "utils/logger.hpp"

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
    static int animation_frame_count = 0;
    static int elapsed_time_tick_rate = 0;
    static int elapsed_time_frame_rate = 0;
    static int elapsed_animation_frame_rate = 0;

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
                Text* tps_text = UI_RENDER_AGENT->get_text("TPS");
                if (tps_text != nullptr)
                    TTF_SetTextString(tps_text->text, ("TPS: "+std::to_string((int)(std::round(ACTUAL_TICK_RATE-0.5)))).c_str(), 0);
                UI_RENDER_AGENT->set_dirty();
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
                Text* fps_text = UI_RENDER_AGENT->get_text("FPS");
                if (fps_text != nullptr)
                    TTF_SetTextString(fps_text->text, ("FPS: "+std::to_string((int)(std::round(ACTUAL_FRAME_RATE-0.5)))).c_str(), 0);
                UI_RENDER_AGENT->set_dirty();
            }
        }
        frame_count = 0;
        elapsed_time_frame_rate = 0;
    }

    if (elapsed_animation_frame_rate >= 1000) {
        int last_animation_frame_rate = ACTUAL_FRAME_RATE;
        ACTUAL_ANIMATION_FRAME_RATE = (int)(std::round((animation_frame_count*1000.0f / elapsed_animation_frame_rate)-0.5));
        //LOG(LogLevel::Debug, "AFPS is %d: %d*1000 / %d",
        //    ACTUAL_ANIMATION_FRAME_RATE, animation_frame_count, elapsed_animation_frame_rate);
        if (DEBUG["show_afps"].get<bool>()) {
            if (last_animation_frame_rate != ACTUAL_ANIMATION_FRAME_RATE) {
                Text* afps_text = UI_RENDER_AGENT->get_text("AFPS");
                if (afps_text != nullptr)
                    TTF_SetTextString(afps_text->text, ("FPS: "+std::to_string(ACTUAL_ANIMATION_FRAME_RATE)).c_str(), 0);
                UI_RENDER_AGENT->set_dirty();
            }
        }
        animation_frame_count = 0;
        elapsed_animation_frame_rate = 0;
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
                // TODO: move to dedecated function
                PLAYERS.push_back(static_cast<std::unique_ptr<Player>>(std::make_unique<PlayerWrapper>(ACTORS_RENDER_AGENT, 0, "Developer",                   "td:human", SDL_Color{0, 255, 255, 255})));
                PLAYERS.push_back(static_cast<std::unique_ptr<Player>>(std::make_unique<PlayerWrapper>(ACTORS_RENDER_AGENT, 1, "Computer "+std::to_string(1), "td:human", SDL_Color{255, 0, 0, 255})));
                CURRENT_PLAYER = 0;
                THIS_PLAYER = 0;
                
                //-// MAP LOADING //-//
                LOG(LogLevel::Info, "Loading map \"%s\"", replace_locations(DEBUG["force_load_map"].get<std::filesystem::path>()).u8string().c_str());
                Uint64 load_start_time = SDL_GetPerformanceCounter();
                Uint64 preformance_frequency = SDL_GetPerformanceFrequency();

                MAIN_MAP = new MapWrapper(MAIN_RENDER_AGENT, DEBUG["force_load_map"].get<std::filesystem::path>(), PLAYERS);
                MAIN_MAP->load_actors();

                // Load Initial chunks
                std::vector<std::tuple<Uint32, Uint32>> initial_chunks;
                if (SETTINGS["loading_type"].get<int>() == 0) {
                    for (int y = 0; y < int(MAIN_MAP->rows); ++y) {
                        for (int x = 0; x < int(MAIN_MAP->cols); ++x) {
                            initial_chunks.push_back(std::tuple<int, int>(x, y));
                        }
                    }
                } else if (SETTINGS["loading_type"].get<int>() == 1) {

                }
                MAIN_MAP->load_chunks(initial_chunks);

                Uint64 elapsed_ticks = SDL_GetPerformanceCounter() - load_start_time;
                double elapsed_ms = (elapsed_ticks / (double)preformance_frequency) * 1000.0;
                LOG(LogLevel::Info, "Loaded Map \"%s\" in %f ms", MAIN_MAP->name.c_str(), elapsed_ms);

                CAMERA.zoom = SETTINGS["initial_camera_zoom"].get<int>();
                int y = 20;
                if (DEBUG["show_fps"].get<bool>()) {
                    UI_RENDER_AGENT->add_text("FPS", "FPS: --", "def_font", 20, y);
                    y += 60;
                }
                if (DEBUG["show_tps"].get<bool>()) {
                    UI_RENDER_AGENT->add_text("TPS", "TPS: --", "def_font", 20, y);
                    y += 60;
                }
                
                if ((SETTINGS["input_mode"].get<int>() == 0) || (SETTINGS["input_mode"].get<int>() == 4)) {
                    // Change to palace actor pos
                    TILE_SELECTION_X = 0;
                    TILE_SELECTION_Y = 0;
                    std::vector<std::string> atlas_ui_textures = {
                        "td:selected_tile"
                    };
                    ACTORS_RENDER_AGENT->bake_atlas("atlas:ui", atlas_ui_textures);
                    MapTile* selected_tile = MAIN_MAP->get_tile(TILE_SELECTION_Y, TILE_SELECTION_X);
                    const int selected_tile_x = (16*(selected_tile->x-selected_tile->y));
                    const int selected_tile_y = (11*(selected_tile->x+selected_tile->y)-(16*(selected_tile->height-1)));
                    const auto [surrounding_height_top, surrounding_height_bottom, surrounding_height_left, surrounding_height_right] = MAIN_MAP->get_surrounding(TILE_SELECTION_X, TILE_SELECTION_Y);
                    uint8_t animation = 0;
                    if (selected_tile->height > surrounding_height_bottom)
                        animation += 1;
                    if (selected_tile->height > surrounding_height_right)
                        animation += 2;
                    selected_tile_indicator = ACTORS_RENDER_AGENT->add_entity("td:selected_tile", animation, selected_tile_x, selected_tile_y, 0, 0, true, true);
                    if (!selected_tile_indicator)
                        LOG(LogLevel::Error, "Could not add entity \"selected_tile_indicator\"");

                    if (selected_tile_indicator != nullptr) {
                        SDL_Rect& selected_tile_rect = selected_tile_indicator->sprite->animations[0].texture_rects[0];
                        CAMERA.x = (selected_tile_indicator->x+(int)(selected_tile_rect.w/2))-(int)((SCREEN_WIDTH/2)/CAMERA.zoom);
                        CAMERA.y = (selected_tile_indicator->y+(int)(selected_tile_rect.h/2))-(int)((SCREEN_HEIGHT/2)/CAMERA.zoom);
                    }
                }

                ROUND = 0;
                last_round = 0;

                MAIN_RENDER_AGENT->set_dirty();
                ACTORS_RENDER_AGENT->set_dirty();
                UI_RENDER_AGENT->set_dirty();
                MODE = 1;

                if (!std::filesystem::exists(replace_locations(DEBUG["force_load_map"].get<std::filesystem::path>().parent_path() / std::filesystem::path(DEBUG["force_load_map"].get<std::filesystem::path>().stem().u8string()+".iff"))))
                    MAIN_MAP->save(DEBUG["force_load_map"].get<std::filesystem::path>().parent_path() / std::filesystem::path(DEBUG["force_load_map"].get<std::filesystem::path>().stem().u8string()+".iff"));
            }
        } else if (MODE == 1) {
            if (ROUND != last_round) {
                LOG(LogLevel::Debug, "Current round is %d.", ROUND);
                PLAYERS[CURRENT_PLAYER]->actor_handler->round();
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
        CURRENT_ANIMATION_FRAME = (CURRENT_ANIMATION_FRAME+1)%12;
        if (DEBUG["all_debug_logs"].get<bool>()) LOG(LogLevel::Debug, "Current animation frame = %d", CURRENT_ANIMATION_FRAME);
        new_animation_frame = true;
        accumulator_animation_frame -= ms_per_animation_frame;
    }

    // Renderring
    if (MODE == 0) {
        // TODO
    } else if (MODE == 1) {
        bool changed_main = MAIN_RENDER_AGENT->render(CAMERA.zoom, CAMERA.x, CAMERA.y, true, RENDER_SETTINGS["resolution"].get<int>());
        bool changed_actors = ACTORS_RENDER_AGENT->render(CAMERA.zoom, CAMERA.x, CAMERA.y, true, RENDER_SETTINGS["resolution"].get<int>(), {0, 0, 0, 0});
        bool changed_ui = UI_RENDER_AGENT->render(UI_ZOOM, 0, 0, true, RENDER_SETTINGS["resolution"].get<int>(), {0, 0, 0, 0}); // TODO: Only overwrite the area of target tex of the old text if the text changes, not the whole target tex
        if (changed_main || changed_actors || changed_ui || new_animation_frame) {
            MAIN_RENDER_AGENT->render_target();
            ACTORS_RENDER_AGENT->render_target();
            UI_RENDER_AGENT->render_target();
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
        ACTORS_RENDER_AGENT->set_dirty();
        UI_RENDER_AGENT->set_dirty();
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

