#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <unordered_map>
#include <vector>
#include <string>
#include <filesystem>
#include <cstdint>
#include <deque>
#include <cmath>
#include <algorithm>
#include <array>
#include "rapidjson/document.h"

#include "renderring/render_agent.hpp"
#include "renderring/shaders.hpp"

#include "main.hpp"
#include "registry.hpp"

#include "utils/logger.hpp"
#include "utils/json.hpp"

#include "settings/render.hpp"
#include "settings/locations.hpp"
#include "settings/debug.hpp"

RenderAgent::RenderAgent(SDL_Renderer* renderer) {
    this->renderer = renderer;
    for (int i = 0; i < animation_frames_count; ++i) {
        target[i] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB332, SDL_TEXTUREACCESS_TARGET, std::ceil(SCREEN_WIDTH/RENDER_SETTINGS["resolution"].get<int>()), std::ceil(SCREEN_HEIGHT/RENDER_SETTINGS["resolution"].get<int>()));
    }
    if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
        text_engine = TTF_CreateRendererTextEngine(renderer);
    }
    root_widget->agent = this;
    root_widget->id = "widget:root";
    widget_lookup["widget:root"] = root_widget.get();
}

RenderAgent::~RenderAgent() {
    if (text_engine != nullptr) {
        TTF_DestroyRendererTextEngine(text_engine);
    }
    for (auto pair : fonts) {
        if (TTF_WasInit()) {
            TTF_CloseFont(pair.second);
        }
    }
}



bool RenderAgent::render(bool clear_renderer, SDL_Color clear_colour) {
    if (dirty[CURRENT_ANIMATION_FRAME]) {
        if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
            // Set target //
            if (
                !target[CURRENT_ANIMATION_FRAME]
                || (target[CURRENT_ANIMATION_FRAME]->w != std::ceil(SCREEN_WIDTH/RENDER_SETTINGS["resolution"].get<int>())) // TODO: remove division
                || (target[CURRENT_ANIMATION_FRAME]->h != std::ceil(SCREEN_HEIGHT/RENDER_SETTINGS["resolution"].get<int>()))
            ) {
                target[CURRENT_ANIMATION_FRAME] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB332, SDL_TEXTUREACCESS_TARGET, std::ceil(SCREEN_WIDTH/RENDER_SETTINGS["resolution"].get<int>()), std::ceil(SCREEN_HEIGHT/RENDER_SETTINGS["resolution"].get<int>()));
            }
            SDL_SetRenderTarget(renderer, target[CURRENT_ANIMATION_FRAME]);

            if (clear_renderer) {
                SDL_SetRenderDrawColor(renderer, clear_colour.r, clear_colour.g, clear_colour.b, clear_colour.a);
                SDL_RenderClear(renderer);
            }

            root_widget->render(renderer, 0, 0, target[CURRENT_ANIMATION_FRAME]->w, target[CURRENT_ANIMATION_FRAME]->h);
        }
        
        dirty[CURRENT_ANIMATION_FRAME] = false;
    }

    if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
        SDL_SetTextureScaleMode(target[CURRENT_ANIMATION_FRAME], SDL_SCALEMODE_NEAREST);
        SDL_SetRenderTarget(renderer, NULL);
        RenderState* current_state = &RENDER_STATES[CURRENT_RENDER_STATE];
        SDL_SetGPURenderState(renderer, current_state->state);
        SDL_RenderTexture(renderer, target[CURRENT_ANIMATION_FRAME], NULL, NULL);
        SDL_SetGPURenderState(renderer, NULL);
    }

    return true;
}

void RenderAgent::set_dirty(bool value) {
    for (bool &frame : dirty) frame = value;
}

SDL_Renderer* RenderAgent::get_renderer() {
    return renderer;
}



bool RenderAgent::replace_player_colours(SDL_Surface* surface, const SDL_Color& colour) {
    LOG(LogLevel::Debug, "Player colour: r: %d g: %d b: %d a: %d", colour.r, colour.g, colour.b, colour.a);

    for (int y = 0; y < surface->h; ++y) {
        for (int x = 0; x < surface->w; ++x) {
            Uint8 r, g, b, a;
            SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a);
            LOG(LogLevel::Debug, "Pixel %d x %d: r: %d g: %d b: %d a: %d", x, y, r, g, b, a);

            if (r == b && g == 0 && a != 0) { // My encoding for player colours
                LOG(LogLevel::Debug, "  --> replacing with r: %d g: %d b: %d", (int)std::round(r*(colour.r/255.0f)), (int)std::round(r*(colour.g/255.0f)), (int)std::round(r*(colour.b/255.0f)));
                if (!SDL_WriteSurfacePixel(
                    surface, x, y,
                    (int)std::round(r*(colour.r/255.0f)),
                    (int)std::round(r*(colour.g/255.0f)),
                    (int)std::round(r*(colour.b/255.0f)),
                    a
                ))
                    LOG(LogLevel::Warning, "Could not replace pixel at %d x %d: %s", x, y, SDL_GetError());

                Uint8 testR, testG, testB, testA;

                SDL_ReadSurfacePixel(
                    surface,
                    x,
                    y,
                    &testR,
                    &testG,
                    &testB,
                    &testA
                );

                LOG(LogLevel::Debug, "After write: r: %d g: %d b: %d a: %d", testR, testG, testB, testA);
            }
        }
    }

    return true;
}

SDL_Texture* RenderAgent::load_texture(const std::string& texture, const SDL_Color& player_colour) {
    // Get path
    std::filesystem::path texture_path = get_png_path(texture);
    if (!std::filesystem::exists(texture_path))
        return nullptr;
    if (DEBUG["all_debug_logs"].get<bool>()) LOG(LogLevel::Debug, "Loading Texture \"%s\"", texture_path.u8string().c_str());

    // Surface
    SDL_Surface* image_surface = IMG_Load(texture_path.u8string().c_str());
    if (!image_surface) {
        LOG(LogLevel::Warning, "Could not load Texture \"%s\": %s", texture_path.u8string().c_str(), SDL_GetError());
        SDL_DestroySurface(image_surface);
    }

    if (player_colour.a != 0) {
        for (int y = 0; y < image_surface->h; ++y) {
            for (int x = 0; x < image_surface->w; ++x) {
                Uint8 r, g, b, a;
                SDL_ReadSurfacePixel(image_surface, x, y, &r, &g, &b, &a);

                if (r == b && g == 0 && a != 0) { // My encoding for player colours
                    //LOG(LogLevel::Debug, "Pixel %d x %d: (r: %d g: %d b: %d a: %d) --> (r: %d g: %d b: %d a: 255)", x, y, r, g, b, a, (int)std::round(r*(player_colour.r/255.0f)), (int)std::round(r*(player_colour.g/255.0f)), (int)std::round(r*(player_colour.b/255.0f)));
                    SDL_WriteSurfacePixel(
                        image_surface, x, y,
                        (int)std::round(r*(player_colour.r/255.0f)),
                        (int)std::round(r*(player_colour.g/255.0f)),
                        (int)std::round(r*(player_colour.b/255.0f)),
                        255
                    );
                }
            }
        }
    }

    // To texture
    if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, image_surface);
        if (!texture) {
            LOG(LogLevel::Warning, "Could not create Texture from Surface: %s", SDL_GetError());
            SDL_DestroySurface(image_surface);
            return nullptr;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        SDL_DestroySurface(image_surface);
        return texture;
    } else if (RENDER_SETTINGS["render_mode"].get<int>() == 2) {
        LOG(LogLevel::Error, "Render Mode \"2\" (Software Renderer) not supportet currently.");
        SDL_DestroySurface(image_surface);
        return nullptr;
    }

    return nullptr;
}

bool RenderAgent::insert_texture(const std::string& id, RenderAgentTexture texture) {
    agent_textures[id] = std::move(texture);
    LOG(LogLevel::Debug, "New texture \"%s\": ptr: \"%p\"; SDL_Texture*: \"%p\"", id.c_str(), static_cast<void*>(&agent_textures[id]), static_cast<void*>((&agent_textures[id])->texture));
    return true;
}

RenderAgentTexture* RenderAgent::get_texture(const std::string& id, bool suppress_logs) {
    for (auto& [key, texture] : agent_textures) {
        if (key == id)
            return &texture;
    }

    if (!suppress_logs)
        LOG(LogLevel::Warning, "Requested non-existent texture \"%s\"", id.c_str());
    return nullptr;
}

void RenderAgent::drop_texture(const std::string& id) {
    agent_textures.erase(id);
}

bool RenderAgent::add_texture(const std::string& id, const std::string& texture_path) {
    SDL_Texture* texture = load_texture(texture_path);
    if (!texture)
        return false;
    RenderAgentTexture render_agent_texture{texture};
    insert_texture(id, std::move(render_agent_texture));
    return true;
}

SDL_Texture* RenderAgent::bake_texture(std::vector<TextureConstructor*> constructors) {
    int array_size = constructors.size();

    // Size
    int surface_width = 0;
    int surface_height = 0;
    for (int i = 0; i < array_size; ++i) {
        if (!constructors[i])
            continue;
        if (!constructors[i]->texture)
            continue;
        surface_width = std::max(surface_width, constructors[i]->x+constructors[i]->texture->w);
        surface_height = std::max(surface_height, constructors[i]->y+constructors[i]->texture->h);
    }
    if (DEBUG["all_debug_logs"].get<bool>())
        LOG(LogLevel::Debug, "Bake surface is %d x %d", surface_width, surface_height);

    // Renderring
    SDL_Texture* old_target = SDL_GetRenderTarget(renderer);
    SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, surface_width, surface_height);
    //SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB332, SDL_TEXTUREACCESS_TARGET, surface_width, surface_height);
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    SDL_SetRenderTarget(renderer, texture);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
    SDL_RenderClear(renderer);
    for (int i = 0; i < array_size; ++i) {
        if (!constructors[i])
            continue;
        if (!constructors[i]->texture)
            continue;
        SDL_FRect dstrect = {
            (float)(constructors[i]->x),
            (float)(constructors[i]->y),
            (float)(constructors[i]->texture->w),
            (float)(constructors[i]->texture->h)
        };
        if (!SDL_RenderTexture(renderer, constructors[i]->texture, NULL, &dstrect))
            LOG(LogLevel::Warning, "Could not render texture: %s", SDL_GetError());
    }

    SDL_SetRenderTarget(renderer, old_target);
    return texture;
}

bool RenderAgent::check_texture_ptr(RenderAgentTexture* ptr) {
    bool found = false;
    for (auto& [key, agent_texture] : agent_textures) {
        if (ptr == &agent_texture) {
            found = true;
            LOG(LogLevel::Debug, "Texture \"%s\": ptr: \"%p\"; SDL_Texture*: \"%p\"", key.c_str(), static_cast<void*>(ptr), static_cast<void*>(ptr->texture));
            break;
        }
    }
    return found;
}



std::filesystem::path RenderAgent::get_png_path(const std::string& name) {
    std::filesystem::path path = REGISTRY->get("textures", name, REGISTRY->get("textures", "td:missing", replace_locations(std::filesystem::path("$texture_dir$/missing.png"))));
    if ((path.extension() == ".json") || (path.extension() == ".jsonc")) {
        rapidjson::Document spritesheet_json = open_json(path);
        if (!spritesheet_json.IsObject()) {
            LOG(LogLevel::Warning, "%s is not a valid sprite sheet: root is not an object!", path.u8string().c_str());
            return LOCATIONS["missing_texture"].get<std::filesystem::path>();
        }
        if (!spritesheet_json.HasMember("texture")) {
            LOG(LogLevel::Warning, "%s is not a valid sprite sheet: it does not contain value \"texture\"", path.u8string().c_str());
            return LOCATIONS["missing_texture"].get<std::filesystem::path>();
        }
        std::filesystem::path texture_path = replace_locations(spritesheet_json["texture"].GetString());
        LOG(LogLevel::Debug, "texture_path extracted from json is: \"%s\"", texture_path.u8string().c_str());
        return texture_path;
    } else {
        return path;
    }
}

bool RenderAgent::find_atlas_pos(RenderAgentTexture* atlas, TextureConstructor* constructor) {
    if (!constructor->texture)
        return false;
    if (!atlas)
        return false;

    std::vector<int>& rows_x = atlas->rows_x;
    std::vector<int>& rows_h = atlas->rows_h;

    int y;
    int iteration = 0;
    while (iteration <= 1000000) {
        y = 0;
        // Rows height is diffrent from textures height
        for (std::size_t row = 0; row < rows_x.size(); ++row) {
            if ((constructor->texture->h == rows_h[row]) && (rows_x[row]+constructor->texture->w <= atlas->size)) {
                constructor->x = rows_x[row];
                constructor->y = y;
                rows_x[row] += constructor->texture->w;
                return true;
            }
            y += rows_h[row];
        }
        // New row, not expanding atlas
        if (y+constructor->texture->h <= atlas->size) {
            constructor->x = 0;
            constructor->y = y;
            rows_x.push_back(constructor->texture->w);
            rows_h.push_back(constructor->texture->h);
            return true;
        }
        // Expanding atlas, starting anew
        int required_size = y + constructor->texture->h;
        for (std::size_t row = 0; row < rows_x.size(); ++row) {
            required_size = std::max(
                required_size,
                rows_x[row] + constructor->texture->w
            );
        }
        if (required_size <= atlas->size)
            return false;
        atlas->size = required_size;
        LOG(LogLevel::Debug, "Expanded atlas size to %d", atlas->size);

        iteration++;
    };
    LOG(LogLevel::Error, "Too many iterations! Stopped.");
    return false;
}

bool RenderAgent::bake_atlas(const std::string& atlas_name, const std::vector<std::string> texture_names, const SDL_Color& player_colour, uint8_t player_num) {
    LOG(LogLevel::Debug, "Baking Atlas \"%s\"..", atlas_name.c_str());
    const int array_size = texture_names.size();
    std::vector<TextureConstructor*> constructors = std::vector<TextureConstructor*>((size_t)array_size, nullptr);
    std::vector<bool> owned = std::vector<bool>((size_t)array_size, false);
    int atlas_size = RENDER_SETTINGS["texture_atlas_size"].get<int>();
    if (!insert_texture(atlas_name, RenderAgentTexture{nullptr, atlas_size}))
        return false;
    RenderAgentTexture* atlas = get_texture(atlas_name);
    
    // Making constructors
    for (int i = 0; i < array_size; ++i) {
        constructors[i] = new TextureConstructor{nullptr, -1, -1};
    }

    // Loading Textures
    for (int i = 0; i < array_size; ++i) {
        RenderAgentTexture* tmp_texture = get_texture(texture_names[i], true);
        if (!tmp_texture) {
            constructors[i]->texture = load_texture(texture_names[i], player_colour);
            owned[i] = true;
            if (!constructors[i]->texture)
                LOG(LogLevel::Warning, "Could not load texture while baking atlas; skipping.");
        } else {
            constructors[i]->texture = tmp_texture->texture;
        }   
    }
    
    // Finding positions
    LOG(LogLevel::Debug, "Finding positions..");
    for (int i = 0; i < array_size; ++i) {
        if (constructors[i]->texture)
            if (!find_atlas_pos(atlas, constructors[i]))
                return false;
    }
    LOG(LogLevel::Debug, "Done finding positions!");

    // Making sprites
    for (int i = 0; i < array_size; ++i) {
        std::string sprite_id = texture_names[i];
        if (player_colour.a != 0)
            sprite_id = sprite_id + "@" + std::to_string(player_num);
        add_sprite(sprite_id, atlas_name, {constructors[i]->x, constructors[i]->y, constructors[i]->texture->w, constructors[i]->texture->h}, REGISTRY->get("textures", texture_names[i], std::filesystem::path("none")));
    }

    // Baking
    atlas->texture = bake_texture(constructors);
    if (!atlas->texture)
        return false;

    // Saving
    if (DEBUG["save_texture_atlases"].get<bool>()) {
        if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
            SDL_Texture* old_target = SDL_GetRenderTarget(renderer);
            if (!SDL_SetRenderTarget(renderer, atlas->texture))
                LOG(LogLevel::Warning, "Could not save atlas \"%s\": could not set render target: %s", atlas_name.c_str(), SDL_GetError());
            SDL_Surface* save_surface = SDL_RenderReadPixels(renderer, NULL);
            if (!save_surface)
                LOG(LogLevel::Warning, "Could not save atlas \"%s\": could not create save surface: %s", atlas_name.c_str(), SDL_GetError());
            if (!SDL_SetRenderTarget(renderer, old_target))
                LOG(LogLevel::Warning, "Could not save atlas \"%s\": could not set render target: %s", atlas_name.c_str(), SDL_GetError());
            const std::filesystem::path atlas_file_path = LOCATIONS["log_dir"].get<std::filesystem::path>() / std::filesystem::path("atlas-'" + atlas_name + "'.png");
            const std::string atlas_file_path_str = atlas_file_path.u8string();
            LOG(LogLevel::Debug, "Saving Atlas \"%s\" to \"%s\".", atlas_name.c_str(), atlas_file_path_str.c_str());
            IMG_SavePNG(save_surface, atlas_file_path_str.c_str());
            SDL_DestroySurface(save_surface);
        }
    }

    // Cleanup
    for (int i = 0; i < array_size; ++i) {
        if (constructors[i]->texture && owned[i])
            SDL_DestroyTexture(constructors[i]->texture);
    }

    LOG(LogLevel::Debug, "Done!");
    return true;
}

bool RenderAgent::add_to_atlas(const std::string& atlas_name, const std::string& texture_name, const SDL_Color& player_colour, uint8_t player_num) {
    RenderAgentTexture* atlas = get_texture(atlas_name);
    if (!atlas)
        return false;
    std::vector<TextureConstructor*> constructors{2, nullptr};
    bool owned = false;
    constructors[0] = new TextureConstructor{atlas->texture, 0, 0};
    if (!constructors[0]->texture)
        return false;
    constructors[1] = new TextureConstructor{nullptr, -1, -1};

    RenderAgentTexture* tmp_texture = get_texture(texture_name, true);
    if (!tmp_texture) {
        constructors[1]->texture = load_texture(texture_name, player_colour);
        owned = true;
        if (!constructors[1]->texture) {
            LOG(LogLevel::Warning, "Could not load texture while baking atlas; abording.");
            SDL_DestroyTexture(constructors[1]->texture);
            return false;
        }
    } else {
        constructors[1]->texture = tmp_texture->texture;
    }

    if (constructors[1]->texture)
        if (!find_atlas_pos(atlas, constructors[1]))
            return false;

    std::string sprite_id = texture_name;
    if (player_colour.a != 0)
        sprite_id = sprite_id + "@" + std::to_string(player_num);
    add_sprite(sprite_id, atlas_name, {constructors[1]->x, constructors[1]->y, constructors[1]->texture->w, constructors[1]->texture->h}, REGISTRY->get("textures", texture_name, std::filesystem::path("none")));

    SDL_Texture* old_atlas = atlas->texture;
    atlas->texture = bake_texture(constructors);
    if (!atlas->texture)
        return false;

    // Saving
    if (DEBUG["save_texture_atlases"].get<bool>()) {
        if (RENDER_SETTINGS["render_mode"].get<int>() == 1) {
            SDL_Texture* old_target = SDL_GetRenderTarget(renderer);
            SDL_SetRenderTarget(RENDERER, atlas->texture);
            SDL_Surface* save_surface = SDL_RenderReadPixels(RENDERER, NULL);
            SDL_SetRenderTarget(RENDERER, old_target);
            const std::filesystem::path atlas_file_path = LOCATIONS["log_dir"].get<std::filesystem::path>() / std::filesystem::path("atlas-'" + atlas_name + "'.png");
            const std::string atlas_file_path_str = atlas_file_path.u8string();
            LOG(LogLevel::Debug, "Saving Atlas \"%s\" to \"%s\".", atlas_name.c_str(), atlas_file_path_str.c_str());
            IMG_SavePNG(save_surface, atlas_file_path_str.c_str());
            SDL_DestroySurface(save_surface);
        }
    }

    if (owned)
        SDL_DestroyTexture(constructors[1]->texture);
    if (old_atlas)
        SDL_DestroyTexture(old_atlas);

    return true;
}



RenderAgentSprite* RenderAgent::get_sprite(const std::string& id, bool suppress_logs) {
    auto it = agent_sprites.find(id);

    if (it != agent_sprites.end())
        return &it->second;

    if (!suppress_logs)
        LOG(LogLevel::Warning, "Requested non-existent sprite \"%s\"", id.c_str());
    return nullptr;
}

bool RenderAgent::add_sprite(const std::string& id, const std::string& texture_id, const SDL_Rect& rect, const std::filesystem::path& sprite_sheet_path) {
    if (get_sprite(id, true) != nullptr) {
        LOG(LogLevel::Warning, "Could not add sprite \"%s\": already exists.", id.c_str());
        return false;
    }
    RenderAgentTexture* texture = get_texture(texture_id);
    if (!texture)
        return false;
    agent_sprites[id] = RenderAgentSprite{id, texture, rect};
    RenderAgentSprite* sprite = &agent_sprites[id];
    if ((sprite_sheet_path.extension() == ".json") || (sprite_sheet_path.extension() == ".jsonc")) {
        rapidjson::Document sprite_sheet = open_json(sprite_sheet_path);
        if (!sprite_sheet.HasMember("w")) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": sprite sheet has no member \"w\"", id.c_str());
            return false;
        }
        if (!sprite_sheet.HasMember("h")) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": sprite sheet has no member \"h\"", id.c_str());
            return false;
        }
        if (!sprite_sheet["w"].IsInt()) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": member \"w\" is not of type Int", id.c_str());
            return false;
        }
        if (!sprite_sheet["h"].IsInt()) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": member \"h\" is not of type Int", id.c_str());
            return false;
        }
        sprite->rect.w = sprite_sheet["w"].GetInt();
        sprite->rect.h = sprite_sheet["h"].GetInt();

        if (!sprite_sheet.HasMember("animations")) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": sprite sheet has no member \"animations\"", id.c_str());
            return false;
        }
        if (!sprite_sheet["animations"].IsArray()) {
            LOG(LogLevel::Warning, "Could not add sprite \"%s\": member \"animations\" is not of type Array", id.c_str());
            return false;
        }
        for (rapidjson::SizeType animation_index = 0; animation_index < sprite_sheet["animations"].Size(); ++animation_index) {
            rapidjson::Value& animation = sprite_sheet["animations"][animation_index];
            if (!animation.IsArray()) {
                LOG(LogLevel::Warning, "Could not add animation (index %d) to sprite \"%s\": animation is not of type Array", animation_index, id.c_str());
                continue;
            }
            if (static_cast<int>(animation.Size()) != animation_frames_count) {
                LOG(LogLevel::Warning, "Could not add animation (index %d) to sprite \"%s\": animation has wrong length: is %zu, expected %d.", animation_index, id.c_str(), animation.Size(), animation_frames_count);
                continue;
            }
            sprite->animations.push_back(std::array<Uint8, animation_frames_count>());
            std::array<Uint8, animation_frames_count>* animation_array = &sprite->animations.back();
            animation_array->fill(0);
            for (rapidjson::SizeType frame_index = 0; frame_index < animation.Size(); ++frame_index) {
                if (!animation[frame_index].IsInt()) {
                    LOG(LogLevel::Warning, "Could not load frame %d of animation %d to sprite \"%s\": animation is not of type Array", static_cast<int>(frame_index), static_cast<int>(animation_index), id.c_str());
                    continue;
                }
                (*animation_array)[frame_index] = static_cast<Uint8>(animation[frame_index].GetInt());
            }
        }
    } else {
        sprite->animations.push_back({});
    }
    LOG(LogLevel::Debug, "Added new Sprite %s", id.c_str());
    /*int animation_index = 0;
    for (const auto& animation : sprite->animations) {
        LOG(LogLevel::Debug, "   %d", animation_index);
        for (int i = 0; i < 12; ++i) {
            LOG(LogLevel::Debug, "      Frame %d: %d", i, animation[i]);
        }
        animation_index++;
    }*/
    return true;
}

void RenderAgent::list_sprites() {
    for (auto& [key, sprite]: agent_sprites) {
        LOG(LogLevel::Debug, "\"%s\": \"%s\"", key.c_str(), sprite.name.c_str());
    }
}

bool RenderAgent::check_sprite_ptr(RenderAgentSprite* ptr) {
    bool found = false;
    for (auto& [key, agent_sprite] : agent_sprites) {
        if (ptr == &agent_sprite) {
            found = true;
            break;
        }
    }
    return found;
}



Widgets::Widget* RenderAgent::get_widget(const std::string& id, bool suppress_logs) {
    const auto it = widget_lookup.find(id);
    if (it == widget_lookup.end()) {
        if (!suppress_logs)
            LOG(LogLevel::Warning, "Requested non-existent widget with id \"%s\".", id.c_str());
        return nullptr;
    }
    return it->second;
}



void RenderAgent::bezier(const std::string& id, Animations::Bezier&& animation) {
    active_animations.insert_or_assign(id, std::move(animation));
}

Animations::Bezier* RenderAgent::get_animation(const std::string& id, bool suppress_logs) {
    const auto it = active_animations.find(id);
    if (it == active_animations.end()) {
        if (!suppress_logs)
            LOG(LogLevel::Warning, "Requested non-existent animation with id \"%s\".", id.c_str());
        return nullptr;
    }
    return &it->second;
}

void RenderAgent::step_animations() {
    for (auto it = active_animations.begin(); it != active_animations.end();) {
        it->second.step();
        if (it->second.is_done())
            it = active_animations.erase(it);
        else
            ++it;
    }
}