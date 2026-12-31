#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "rapidjson/document.h"
#include "rapidjson/rapidjson.h"
#include <cmath>

#include "utils/logger.hpp"
#include "utils/json.hpp"
#include "utils/coordinates.hpp"

#include "settings/debug.hpp"
#include "settings/render.hpp"
#include "settings/locations.hpp"

#include "renderring/widgets.hpp"
#include "renderring/agent_datatypes.hpp"
#include "renderring/render_agent.hpp"

#include "mods/functions.hpp"
#include "mods/mods.hpp"

#include "main.hpp"

namespace Widgets {
    Widget::Widget(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio, Sint32 max_children):
        agent(agent), id(id), x_ratio(x_ratio), y_ratio(y_ratio), width_ratio(width_ratio), height_ratio(height_ratio), max_children(max_children) {}

    Widget::Widget(RenderAgent* agent, const rapidjson::Value& data, Sint32 max_children): max_children(max_children) {
        if (!data.IsObject()) {
            LOG(LogLevel::Error, "Could not load widget: data is not an object");
            return;
        }
        if (!data.HasMember("id")) {
            LOG(LogLevel::Error, "Could not load widget: data has no member \"id\".");
            return;
        }
        if (!data["id"].IsString()) {
            LOG(LogLevel::Error, "Could not load widget: data member \"id\" is of wrong type.");
            return;
        }
        if (!data.HasMember("type")) {
            LOG(LogLevel::Error, "Could not load widget: data has no member \"type\".");
            return;
        }
        if (!data["type"].IsString()) {
            LOG(LogLevel::Error, "Could not load widget: data member \"type\" is of wrong type.");
            return;
        }
        const std::string type = data["type"].GetString();
        this->agent = agent;
        id = data["id"].GetString();

        if (data.HasMember("x")) {
            if (!data["x"].IsFloat())
                LOG(LogLevel::Warning, "Error loading widget [\"%s\"]: optional member \"x\" is not of type \"float\".", id.c_str());
            else
                x_ratio = data["x"].GetFloat();
        } else
            x_ratio = 0.0f;
        if (data.HasMember("y")) {
            if (!data["y"].IsFloat())
                LOG(LogLevel::Warning, "Error loading widget [\"%s\"]: optional member \"y\" is not of type \"float\".", id.c_str());
            else
                y_ratio = data["y"].GetFloat();
        } else
            y_ratio = 0.0f;
        if (data.HasMember("w")) {
            if (!data["w"].IsFloat())
                LOG(LogLevel::Warning, "Error loading widget [\"%s\"]: optional member \"w\" is not of type \"float\".", id.c_str());
            else
                width_ratio = data["w"].GetFloat();
        } else
            width_ratio = 1.0f;
        if (data.HasMember("h")) {
            if (!data["h"].IsFloat())
                LOG(LogLevel::Warning, "Error loading widget [\"%s\"]: optional member \"h\" is not of type \"float\".", id.c_str());
            else
                height_ratio = data["h"].GetFloat();
        } else
            height_ratio = 1.0f;

        if (data.HasMember("keybinds")) {
            if (!data["keybinds"].IsObject())
                LOG(LogLevel::Warning, "Error loading keybinds of widget [\"%s\"]: optional member \"keybinds\" is not of type \"Object\".", id.c_str());
            else {
                const rapidjson::Value& keybind_json = data["keybinds"];
                for (rapidjson::Value::ConstMemberIterator itr = keybind_json.MemberBegin(); itr != keybind_json.MemberEnd(); ++itr) {
                    if (!itr->name.IsString()) {
                        LOG(LogLevel::Warning, "Error loading keybinds of widget [\"%s\"]: scancode key is not of type \"String\"", id.c_str());
                        continue;
                    }
                    const std::string key_str = itr->name.GetString();
                    const SDL_Scancode scancode = SDL_GetScancodeFromName(key_str.c_str()); // TODO: make own SDL_Scancode <-> string mapping
                    if (scancode == SDL_SCANCODE_UNKNOWN) {
                        LOG(LogLevel::Warning, "Error loading keybinds of widget [\"%s\"]: no scancode found for \"%s\"", id.c_str(), key_str.c_str());
                        continue;
                    }

                    if (!itr->value.HasMember("delay") || !itr->value["delay"].IsInt()) {
                        LOG(LogLevel::Warning, "Error loading keybinds of widget [\"%s\"]: needed member \"delay\" not found or not of type \"Int\"", id.c_str());
                        continue;
                    }
                    if (!itr->value.HasMember("functions") || !itr->value["functions"].IsArray()) {
                        LOG(LogLevel::Warning, "Error loading keybinds of widget [\"%s\"]: needed member \"functions\" not found or not of type \"Array\"", id.c_str());
                        continue;
                    }
                    Keybind keybind;
                    keybind.delay = itr->value["delay"].GetInt();
                    if (itr->value.HasMember("initial_delay") && itr->value["initial_delay"].IsInt())
                        keybind.initial_delay = itr->value["initial_delay"].GetInt();
                    else
                        keybind.initial_delay = keybind.delay;
                    LOG(LogLevel::Debug, "Widget [\"%s\"]: Keybind of code \"%s\" with delay: %u, initial_delay: %u", id.c_str(), key_str.c_str(), keybind.delay, keybind.initial_delay);

                    FunctionCall fun_call;
                    for (rapidjson::SizeType i = 0; i < itr->value["functions"].Size(); i++) {
                        fun_call.args.clear();
                        if (!itr->value["functions"][i].HasMember("function") || !itr->value["functions"][i].HasMember("arguments")) {
                            LOG(LogLevel::Warning, "Error loading a function of keybind \"%s\" of widget [\"%s\"]: missing one or more members of [\"function\", \"arguments\"]", key_str.c_str(), id.c_str());
                            continue;
                        }
                        if (!itr->value["functions"][i]["function"].IsString() || !itr->value["functions"][i]["arguments"].IsArray()) {
                            LOG(LogLevel::Warning, "Error loading a function of keybind \"%s\" of widget [\"%s\"]: one or more members are of wrong type (expected [string, array])", key_str.c_str(), id.c_str());
                            continue;
                        }
                        fun_call.id = ModFunctionID{itr->value["functions"][i]["function"].GetString()};
                        fun_call.args.push_back(FunctionCallArgument{id});
                        fun_call.load_args(itr->value["functions"][i]["arguments"]);
                        keybind.functions.push_back(fun_call);
                    }
                    keybinds[scancode] = std::move(keybind);
                }
            }
        }

        if (data.HasMember("children")) {
            if (!data["children"].IsArray())
                LOG(LogLevel::Warning, "Error loading widget [\"%s\"]: optional member \"children\" is not of type \"Array\".", id.c_str());
            else {
                const size_t child_count = data["children"].Size();
                if ((max_children >= 0) && (static_cast<Sint32>(child_count) > max_children))
                    LOG(LogLevel::Warning, "Error while loading widget [\"%s\"]: optional member \"children\" is not of type \"Array\".", id.c_str());
                else
                    for (size_t i = 0; i < child_count; ++i) {
                        if (!data["children"][i].HasMember("type") || !data["children"][i]["type"].IsString()) {
                            LOG(LogLevel::Warning, "Could not load child %d of widget [\"%s\"]: has no member \"type\" or member \"type\" is not of type \"String\"", child_count, id.c_str());
                            continue;
                        }
                        const auto it = factories.find(data["children"][i]["type"].GetString());
                        if (it == factories.end()) {
                            LOG(LogLevel::Warning, "Could not load child %d of widget [\"%s\"]: type \"%s\" not recognised.", child_count, id.c_str(), type.c_str());
                            continue;
                        }
                        add_child(it->second(agent, data["children"][i]));
                    }
            }
        }

        LOG(LogLevel::Debug, "New Widget: [\"%s\"] of type \"%s\" at (%.1f, %.1f), size %.1fx%.1f", id.c_str(), type.c_str(), x_ratio, y_ratio, width_ratio, height_ratio);
    }

    bool Widget::add_child(std::unique_ptr<Widget> child) {
        if (!child)
            return false;
        if ((max_children >= 0) && (static_cast<Sint32>(children.size()) >= max_children)) {
            LOG(LogLevel::Error, "Could not add child to Widget [%s]: too many children (%zu >= %d)", id.c_str(), children.size(), max_children);
            return false;
        }
        if (agent->widget_lookup.find(child->id) != agent->widget_lookup.end()) {
            LOG(LogLevel::Warning, "Tried to add widget with id [\"%s\"] but this id already exists in widget_lookup.", child->id.c_str());
            return false;
        }
        children.push_back(std::move(child));
        if (children.back()->id != "widget:none") {
            agent->widget_lookup[children.back()->id] = children.back().get();
        }
        return true;
    }

    bool Widget::render(SDL_Renderer* /*renderer*/, int /*x*/, int /*y*/, int /*width*/, int /*height*/) {
        //LOG(LogLevel::Debug, "Renderring Widgets::Widget [\"%s\"] at (%d, %d) and %dx%d", id.c_str(), x, y, width, height);
        return true;
    }

    void Widget::set_zoom(Uint8 new_zoom) {
        this->zoom = new_zoom;
        for (auto& child : children) {
            child->set_zoom(zoom);
        }
    }

    bool Widget::update(SDL_Event* event) {
        if (event->type == SDL_EVENT_KEY_DOWN || event->type == SDL_EVENT_KEY_UP) {
            const auto it = keybinds.find(event->key.scancode);
            if (it != keybinds.end()) {
                Keybind& keybind = it->second;
                keybind.down = (event->type == SDL_EVENT_KEY_DOWN);
                if (event->type == SDL_EVENT_KEY_UP) {
                    keybind.initial = true;
                    keybind.state = 0;
                }
                return true;
            } else {
                for (std::unique_ptr<Widget>& child : children) {
                    if (child->update(event))
                        return true;
                }
            }
        }
        return false;
    }

    void Widget::tick() {
        for (auto& [scancode, keybind] : keybinds) {
            if (keybind.down) {
                if (keybind.state == 0) {
                    for (const FunctionCall& call : keybind.functions) {
                        MOD_SERVER->execute(call);
                    }
                    if (keybind.initial) {
                        keybind.state = keybind.initial_delay;
                        keybind.initial = false;
                    } else
                        keybind.state = keybind.delay;
                } else {
                    if (keybind.state > 0) // to make a delay of -1 be infinite
                        keybind.state--;
                }
            }
        }
        for (std::unique_ptr<Widget>& child : children) {
            child->tick();
        }
    }


    Bubbles::Bubbles(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
        Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, -1) {}

    Bubbles::Bubbles(RenderAgent* agent, const rapidjson::Value& data):
        Widget(agent, data, -1) {}

    bool Bubbles::render(SDL_Renderer* renderer, int x, int y, int width, int height) {
        //LOG(LogLevel::Debug, "Renderring Widgets::Bubbles [\"%s\"] at (%d, %d) and %dx%d", id.c_str(), x, y, width, height);
        Uint32 child_x, child_y;
        Uint32 child_w, child_h;
        for (auto& child : children) {
            child_x = static_cast<Uint32>(std::ceil((child->x_ratio <= 1.0f) ? width*child->x_ratio  : child->x_ratio));
            child_y = static_cast<Uint32>(std::ceil((child->y_ratio <= 1.0f) ? height*child->y_ratio : child->y_ratio));
            child_w = static_cast<Uint32>((child->width_ratio  <= 1.0f) ? std::ceil(width*child->width_ratio)-child_x   : std::ceil(child->width_ratio));
            child_h = static_cast<Uint32>((child->height_ratio <= 1.0f) ? std::ceil(height*child->height_ratio)-child_y : std::ceil(child->height_ratio));
            child->render(renderer, x+child_x, y+child_y, child_w, child_h);
        }
        return true;
    }


    Pages::Pages(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
        Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, -1) {}

    Pages::Pages(RenderAgent* agent, const rapidjson::Value& data):
        Widget(agent, data, -1) {}

    bool Pages::render(SDL_Renderer* renderer, int x, int y, int width, int height) {
        //LOG(LogLevel::Debug, "Renderring Widgets::Pages [\"%s\"] at (%d, %d) and %dx%d", id.c_str(), x, y, width, height);
        if ((static_cast<Uint16>(children.size()) <= current_page) && (children.size() != 0)) {
            LOG(LogLevel::Error, "Could not render Pages [%s]: current_page out of bounds (%d > %zu).", id.c_str(), max_children, children.size());
            return false;
        }
        if (static_cast<Uint16>(children.size()) <= current_page)
            return true;

        std::unique_ptr<Widget>& child = children[current_page];
        return child->render(renderer, x+(width*child->x_ratio), y+(height*child->y_ratio), width*child->width_ratio, height*child->height_ratio);
    }

    bool Pages::load_page(const std::filesystem::path& layout_file) {
        rapidjson::Document document = open_json(replace_locations(layout_file));
        if (!document.HasMember("type") || !document["type"].IsString()) {
            LOG(LogLevel::Warning, "Pages [%s]: could not load page from \"%s\": has no member \"type\" or member \"type\" is not of type \"String\"", id.c_str(), layout_file.u8string().c_str());
            return false;
        }
        const auto it = factories.find(document["type"].GetString());
        if (it == factories.end()) {
            LOG(LogLevel::Warning, "Pages [%s]: could not load page from \"%s\": type \"%s\" not recognised.", id.c_str(), layout_file.u8string().c_str(), document["type"].GetString());
            return false;
        }
        return add_child(it->second(agent, document));
    }

    Uint16 Pages::switch_page(const Uint16 page_index) {
        if (static_cast<Uint16>(children.size()) <= page_index)
            return current_page;
        current_page = page_index;
        return current_page;
    }

    Uint16 Pages::switch_page(const std::string& page_name) {
        Uint16 page_index = 0;
        for (std::unique_ptr<Widget>& child : children) {
            if (child->id == page_name) {
                current_page = page_index;
                return current_page;
            }
            page_index++;
        }
        LOG(LogLevel::Error, "Pages [%s]: Could not switch page: page name \"%s\" not found.", id.c_str(), page_name.c_str());
        return current_page;
    }


    VerticalLayout::VerticalLayout(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
        Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, -1) {}

    VerticalLayout::VerticalLayout(RenderAgent* agent, const rapidjson::Value& data):
        Widget(agent, data, -1) {}

    bool VerticalLayout::render(SDL_Renderer* /*renderer*/, int /*x*/, int /*y*/, int /*width*/, int /*height*/) {
        //LOG(LogLevel::Debug, "Renderring Widgets::VerticalLayout [\"%s\"] at (%d, %d) and %dx%d", id.c_str(), x, y, width, height);
        LOG(LogLevel::Error, "VerticalLayout::render has not yet been implemented!"); 
        return true;
    }


    Uint32 MapView::_mix32(Uint32 x) noexcept {
        static const Uint32 salt1 = SDL_rand_bits();
        static const Uint32 salt2 = SDL_rand_bits();
        x ^= x >> 16;
        x *= salt1;
        x ^= x >> 15;
        x *= salt2;
        x ^= x >> 16;
        return x;
    }

    Uint32 MapView::_range_from_hash(Uint32 hash, Uint8 count) noexcept {
        return static_cast<Uint32>((static_cast<Uint64>(hash) * count) >> 32);
    }

    Uint32 MapView::_coord_hash(const TileCoords& coords) noexcept {
        static const Uint32 salt = SDL_rand_bits();
        Uint32 hash = salt;
        hash = _mix32(hash ^ coords.x);
        hash = _mix32(hash ^ coords.y);
        return hash;
    }

    Uint32 MapView::_layer_hash(Uint32 hash, Uint8 layer) noexcept {
        return _mix32(hash ^ layer);;
    }

    std::string MapView::_general_actor_id(const std::string& input) {
        std::string str = input;
        auto pos = str.find('@');
        if (pos != std::string::npos) {
            str.resize(pos);
        }
        return str;
    }

    Uint8 MapView::_player_from_id(const std::string& input) {
        auto pos = input.find('@');
        if (pos != std::string::npos) {
            return static_cast<Uint8>(std::stoi(input.substr(pos + 1)));
        }
        return 0;
    }
    
    MapView::MapView(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
        Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, 0) {}

    MapView::MapView(RenderAgent* agent, const rapidjson::Value& data):
        Widget(agent, data, -1) {}

    bool MapView::add_child(std::unique_ptr<Widget> /*child*/) {
        return false;
    }

    bool MapView::render(SDL_Renderer* renderer, int x, int y, int width, int height) {
        if (!map) {
            LOG(LogLevel::Error, "Could not render MapView [\"%s\"]: map is a nullptr", id.c_str());
            return false;
        }

        if (RENDER_SETTINGS.Misc.render_mode.get<int>() == 1) {
            static std::vector<MapTile*> tiles;
            static WindowCoords old_view_xy{0, 0};
            static WindowCoords old_view_wh{0, 0};
            MapTile* selected_tile = map->get_tile(TILE_SELECTION);
            const WindowCoords view_wh{
                static_cast<Sint32>(std::ceil(width*inverse_zoom)),
                static_cast<Sint32>(std::ceil(height*inverse_zoom))
            };
            const WindowCoords camera_offset{
                static_cast<Sint32>(std::ceil(view_wh.x/2)),
                static_cast<Sint32>(std::ceil(view_wh.y/2))
            };
            const WindowCoords view_xy{
                static_cast<Sint32>(CAMERA.x-camera_offset.x+texx),
                static_cast<Sint32>(CAMERA.y-camera_offset.y+texy)
            };
            if (view_xy.x != old_view_xy.x || view_xy.y != old_view_xy.y ||
                view_wh.x != old_view_wh.x || view_wh.y != old_view_wh.y
            ) {
                dirty();
            }

            if (dirty_view) {
                tiles.clear();

                if (view_wh.x != old_view_wh.x || view_wh.y != old_view_wh.y) {
                    LOG(LogLevel::Debug, "Rebuilding map render target..");
                    if (target) {
                        SDL_DestroyTexture(target);
                        target = nullptr;
                    }
                    target = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, view_wh.x, view_wh.y);
                    SDL_SetTextureScaleMode(target, SDL_SCALEMODE_NEAREST);
                }

                const MapCoords upper_bounds = view_xy.to_map_coords();
                const MapCoords lower_bounds = (view_xy + view_wh).to_map_coords();
                MapChunk* chunk;
                for (Uint32 chunk_y = std::max(static_cast<Uint32>(1), upper_bounds.chunk_y)-1; chunk_y < std::min(map->rows, lower_bounds.chunk_y+2); ++chunk_y) {
                    for (Uint32 chunk_x = std::max(static_cast<Uint32>(1), upper_bounds.chunk_x)-1; chunk_x < std::min(map->cols, lower_bounds.chunk_x+2); ++chunk_x) {
                        chunk = map->get_chunk({chunk_x, chunk_y});
                        for (Uint8 tile_y = 0; tile_y < chunk_size; ++tile_y) {
                            for (Uint8 tile_x = 0; tile_x < chunk_size; ++tile_x) {
                                tiles.push_back(&chunk->data[tile_x][tile_y]);
                            }
                        }
                    }
                }
                old_view_xy = view_xy;
                old_view_wh = view_wh;
                dirty_view = false;
            }
            SDL_Texture* old_target = SDL_GetRenderTarget(renderer);
            SDL_SetRenderTarget(renderer, target);
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 0);
            SDL_RenderClear(renderer);

            WindowCoords tile_coords;
            RenderAgentSprite* top_sprite;
            RenderAgentSprite* bottom_sprite;
            RenderAgentSprite* actor_sprite;
            Sint32 top_tile_y;
            SDL_FRect src_frect, dst_frect;
            Uint8 animation, offset, frame;
            Uint32 coords_hash, layer_hash;
            for (MapTile* tile : tiles) {
                if (tile->top_index >= tile_sprites.size()) {
                    for (size_t i = tile_sprites.size(); i < map->tile_ids.size(); ++i) {
                        if (i == 0) { // index 0 is always "td:none" for the tile ids
                            tile_sprites.push_back(nullptr);
                            continue;
                        }

                        if (!agent->add_to_atlas(atlas_name, map->tile_ids[i])) {
                            LOG(LogLevel::Error, "Could not add texture \"%s\" to map atlas.", map->tile_ids[i].c_str());
                            tile_sprites.push_back(nullptr);
                            continue;
                        }
                        tile_sprites.push_back(agent->get_sprite(map->tile_ids[i]));
                    }
                }
                if (tile->base_index >= tile_sprites.size()) {
                    for (size_t i = tile_sprites.size(); i < map->tile_ids.size(); ++i) {
                        if (i == 0) { // index 0 is always "td:none" for the tile ids
                            tile_sprites.push_back(nullptr);
                            continue;
                        }
                            
                        if (!agent->add_to_atlas(atlas_name, map->tile_ids[i])) {
                            LOG(LogLevel::Error, "Could not add texture \"%s\" to map atlas.", map->tile_ids[i].c_str());
                            tile_sprites.push_back(nullptr);
                            continue;
                        }
                        tile_sprites.push_back(agent->get_sprite(map->tile_ids[i]));
                    }
                }
                if (tile->surrounding_height == 0xFF)
                    tile->surrounding_height = map->get_surrounding(tile->coords);

                coords_hash = _coord_hash(tile->coords);

                tile_coords   = tile->coords.to_window_coords() - view_xy;
                top_sprite    = tile_sprites[tile->top_index];
                bottom_sprite = tile_sprites[tile->base_index];
                top_tile_y    = tile_coords.y - (texy*tile->height);
                if (tile_coords.x < view_wh.x &&
                    tile_coords.x + texx*2 > 0 &&
                    top_tile_y < view_wh.y &&
                    tile_coords.y + texy*2 > 0
                ) {
                    if (bottom_sprite) {
                        for (Uint8 height_index = std::max((Uint8)1, tile->surrounding_height)-1; height_index < tile->height; ++height_index) {
                            layer_hash = _layer_hash(coords_hash, height_index);
                            animation  = _range_from_hash(_mix32(layer_hash ^ 0x68BC21EBU), bottom_sprite->animations.size());
                            //offset     = _range_from_hash(_mix32(layer_hash ^ 0x02E5BE93U), animation_frames_count);
                            offset = 0;
                            frame = CURRENT_ANIMATION_FRAME + offset;
                            if (frame >= animation_frames_count)
                                frame -= animation_frames_count;

                            src_frect = {
                                (float)(bottom_sprite->rect.x+(bottom_sprite->animations[animation][frame]*bottom_sprite->rect.w)),
                                (float)(bottom_sprite->rect.y+(animation                                  *bottom_sprite->rect.h)),
                                (float)bottom_sprite->rect.w,
                                (float)bottom_sprite->rect.h
                            };
                            dst_frect = {
                                (float)(tile_coords.x),
                                (float)(tile_coords.y-(texy*height_index)),
                                (float)(bottom_sprite->rect.w),
                                (float)(bottom_sprite->rect.h)
                            };

                            if (!SDL_RenderTexture(renderer, bottom_sprite->texture->texture, &src_frect, &dst_frect))
                                LOG(LogLevel::Warning, "MapView [%s]: Could not render tile bottom at (%.0f, %.0f): %s", id.c_str(), dst_frect.x, dst_frect.y, SDL_GetError());
                        }
                    }
                    if (top_sprite) {
                        animation  = _range_from_hash(_mix32(coords_hash ^ 0x68BC21EBU), top_sprite->animations.size());
                        //offset     = _range_from_hash(_mix32(coords_hash ^ 0x02E5BE93U), animation_frames_count);
                        offset = 0;
                        frame = CURRENT_ANIMATION_FRAME + offset;
                        if (frame >= animation_frames_count)
                            frame -= animation_frames_count;

                        src_frect = {
                            (float)(top_sprite->rect.x+(top_sprite->animations[animation][frame]*top_sprite->rect.w)),
                            (float)(top_sprite->rect.y+(animation                               *top_sprite->rect.h)),
                            (float)top_sprite->rect.w,
                            (float)top_sprite->rect.h
                        };
                        dst_frect = {
                            (float)(tile_coords.x),
                            (float)(tile_coords.y-(texy*(tile->height-1))),
                            (float)(top_sprite->rect.w),
                            (float)(top_sprite->rect.h)
                        };

                        if (!SDL_RenderTexture(renderer, top_sprite->texture->texture, &src_frect, &dst_frect))
                            LOG(LogLevel::Warning, "MapView [%s]: Could not render tile top at (%.0f, %.0f): %s", id.c_str(), dst_frect.x, dst_frect.y, SDL_GetError());
                    }
                    if (selected_tile_sprite && (TILE_SELECTION == tile->coords)) {
                        src_frect = {
                            (float)selected_tile_sprite->rect.x,
                            (float)selected_tile_sprite->rect.y,
                            (float)selected_tile_sprite->rect.w,
                            (float)selected_tile_sprite->rect.h
                        };
                        dst_frect = {
                            (float)(tile_coords.x),
                            (float)(tile_coords.y-(texy*(tile->height-1))),
                            (float)(selected_tile_sprite->rect.w),
                            (float)(selected_tile_sprite->rect.h)
                        };

                        if (!SDL_RenderTexture(renderer, selected_tile_sprite->texture->texture, &src_frect, &dst_frect))
                            LOG(LogLevel::Warning, "MapView [%s]: Could not render selected tile indicator at (%.0f, %.0f): %s", id.c_str(), dst_frect.x, dst_frect.y, SDL_GetError());
                    }
                    if (selected_tile_sprite && (selected_tile->height == tile->height) && ((TILE_SELECTION == tile->coords-TileCoords{1, 0}) || (TILE_SELECTION == tile->coords-TileCoords{0, 1})) && !(TILE_SELECTION == tile->coords)) {
                        Uint32 src_y = (TILE_SELECTION == tile->coords-TileCoords{1, 0})
                            ? selected_tile_sprite->rect.y+selected_tile_sprite->rect.h
                            : selected_tile_sprite->rect.y+(2*selected_tile_sprite->rect.h);
                        src_frect = {
                            (float)selected_tile_sprite->rect.x,
                            (float)src_y,
                            (float)selected_tile_sprite->rect.w,
                            (float)selected_tile_sprite->rect.h
                        };
                        dst_frect = {
                            (float)(tile_coords.x),
                            (float)(tile_coords.y-(texy*(tile->height-1))),
                            (float)(selected_tile_sprite->rect.w),
                            (float)(selected_tile_sprite->rect.h)
                        };

                        if (!SDL_RenderTexture(renderer, selected_tile_sprite->texture->texture, &src_frect, &dst_frect))
                            LOG(LogLevel::Warning, "MapView [%s]: Could not render selected tile indicator frame at (%.0f, %.0f): %s", id.c_str(), dst_frect.x, dst_frect.y, SDL_GetError());
                    }
                        
                    if (tile->actors.size() != 0) {
                        for (const ActorInstance* actor : tile->actors) {
                            if (actor->parent->sprite >= actor_sprites.size()) {
                                LOG(LogLevel::Debug, "Actor IDs:");
                                for (const std::string& actor_id : map->actor_ids) {
                                    LOG(LogLevel::Debug, "   %s", actor_id.c_str());
                                }
                                for (size_t i = actor_sprites.size(); i < map->actor_ids.size(); ++i) {
                                    if (map->actor_ids[i].find('@') != std::string::npos) {
                                        if (!agent->add_to_atlas(atlas_name, _general_actor_id(map->actor_ids[i]), map->players[_player_from_id(map->actor_ids[i])]->colour, _player_from_id(map->actor_ids[i]))) {
                                            LOG(LogLevel::Error, "Could not add texture \"%s\" to map atlas.", _general_actor_id(map->actor_ids[i]).c_str());
                                            actor_sprites.push_back(nullptr);
                                            continue;
                                        }
                                        actor_sprites.push_back(agent->get_sprite(map->actor_ids[i]));
                                    } else {
                                        actor_sprites.push_back(nullptr);
                                    }
                                }
                            }

                            actor_sprite = actor_sprites[actor->parent->sprite];
                            if (actor_sprite) {
                                animation  = _range_from_hash(_mix32(coords_hash ^ 0x68BC21EBU), actor_sprite->animations.size());
                                offset = 0;
                                frame = CURRENT_ANIMATION_FRAME + offset;
                                if (frame >= animation_frames_count)
                                    frame -= animation_frames_count;

                                src_frect = {
                                    (float)(actor_sprite->rect.x+(actor_sprite->animations[animation][frame]*actor_sprite->rect.w)),
                                    (float)(actor_sprite->rect.y+(animation                                 *actor_sprite->rect.h)),
                                    (float)actor_sprite->rect.w,
                                    (float)actor_sprite->rect.h
                                };
                                dst_frect = {
                                    (float)(tile_coords.x),
                                    (float)(tile_coords.y-(texy*tile->height)),
                                    (float)(actor_sprite->rect.w),
                                    (float)(actor_sprite->rect.h)
                                };

                                if (!SDL_RenderTexture(renderer, actor_sprite->texture->texture, &src_frect, &dst_frect))
                                    LOG(LogLevel::Warning, "MapView [%s]: Could not render actor \"%s\" at (%.0f, %.0f): %s", actor->parent->id.c_str(), id.c_str(), dst_frect.x, dst_frect.y, SDL_GetError());
                            }
                        }
                    }
                }
            }

            SDL_SetRenderTarget(renderer, old_target);
            SDL_FRect frect = {
                (float)x,
                (float)y,
                (float)view_wh.x*zoom,
                (float)view_wh.y*zoom
            };
            SDL_RenderTexture(renderer, target, NULL, &frect);
        }
        return true;
    }

    void MapView::set_zoom(Uint8 new_zoom) {
        dirty();
        zoom = new_zoom;
        inverse_zoom = 1.0f / zoom;
    }

    bool MapView::set_map(Map* map) {
        if (!map)
            return false;
        this->map = map;
        tile_sprites.clear();
        actor_sprites.clear();
        atlas_name = "atlas:" + this->map->name;
        std::vector<std::string> tile_textures;
        tile_textures.push_back("td:tile_missing");
        tile_textures.push_back("td:top_missing");
        tile_textures.push_back("td:missing");
        tile_textures.push_back("td:selected_tile");
        if (!agent->bake_atlas(atlas_name, tile_textures)) {
            LOG(LogLevel::Error, "Could not bake map atlas \"%s\"", atlas_name.c_str());
            return false;
        }
        selected_tile_sprite = agent->get_sprite("td:selected_tile");
        return true;
    }

    void MapView::dirty() {
        dirty_view = true;
    }

    Text::Text(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
        Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, 0) {};

    Text::Text(RenderAgent* agent, const rapidjson::Value& data):
        Widget(agent, data, -1) {}

    Text::~Text() {
        if (text) {
            LOG(LogLevel::Debug, "Destroying TTF_Text: %p", (void*)text);
            TTF_DestroyText(text);
            text = nullptr;
        }
    }

    bool Text::add_child(std::unique_ptr<Widget> /*child*/) {
        return false;
    }

    // TODO: Caching to SDL_Texture
    bool Text::render(SDL_Renderer* /*renderer*/, int x, int y, int /*width*/, int /*height*/) { // TODO: implement max w/h & zoom
        //LOG(LogLevel::Debug, "Renderring Widgets::Text [\"%s\"] at (%d, %d) and %dx%d", id.c_str(), x, y, width, height);
        TTF_DrawRendererText(text, x, y);
        return true;
    }

    bool Text::set_text(const std::string& text, const std::string& font, SDL_Color colour, bool caching) {
        this->colour = colour;
        this->caching = caching;
        this->font = agent->get_font(font, true);
        if (this->font == nullptr) {
            LOG(LogLevel::Warning, "Adding text \"%s\" failed: font \"%s\" does not exist.", id.c_str(), font.c_str());
            return false;
        }
        this->text = TTF_CreateText(agent->text_engine, this->font, text.c_str(), 0);
        if (this->text == nullptr) {
            LOG(LogLevel::Warning, "Adding text \"%s\" failed: creating text failed: %s", id.c_str(), SDL_GetError());
            return false;
        }
        if (!TTF_SetTextColor(this->text, colour.r, colour.g, colour.b, colour.a)) {
            LOG(LogLevel::Warning, "Could not set text colour of \"%s\" to {%d, %d, %d, %d}: %s", id.c_str(), colour.r, colour.g, colour.b, colour.a, SDL_GetError());
            this->colour = {255, 255, 255, 255};
            return false;
        }
        return true;
    }

    bool Text::update_text(const std::string& new_text) {
        return TTF_SetTextString(this->text, new_text.c_str(), 0);
    }
}