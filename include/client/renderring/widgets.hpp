#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "rapidjson/document.h"
#include <deque>
#include <memory>
#include <string>
#include <functional>
#include <unordered_map>

#include "utils/json.hpp"

#include "renderring/agent_datatypes.hpp"

#include "map.hpp"
#include "keybinds.hpp"

class RenderAgent;

enum class Anchor {
    top_left,
    bottom_left,
    top_right,
    bottom_right,
    middle
};

namespace Widgets {
    class Widget {
        private:
        public:
            RenderAgent* agent;
            std::string id;
            float x_ratio, y_ratio;
            float width_ratio, height_ratio;
            Sint32 max_children;
            std::deque<std::unique_ptr<Widget>> children;
            Uint8 zoom;
            std::unordered_map<SDL_Scancode, Keybind> keybinds;

            Widget(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio, Sint32 max_children);
            Widget(RenderAgent* agent, const rapidjson::Value& data, Sint32 max_children);
            ~Widget() = default;

            Widget(const Widget&) = delete;
            Widget& operator=(const Widget&) = delete;

            Widget(Widget&&) = delete;
            Widget& operator=(Widget&&) = delete;

            virtual bool add_child(std::unique_ptr<Widget> child);
            virtual bool render(SDL_Renderer* renderer, int x, int y, int width, int height);
            virtual void set_zoom(Uint8 new_zoom);
            virtual bool update(SDL_Event* event);
            virtual void tick();
    };

    class Bubbles : public Widget {
        private:
        public:
            Bubbles(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            Bubbles(RenderAgent* agent, const rapidjson::Value& data);
            ~Bubbles() = default;

            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
    };

    class Pages : public Widget {
        private:
        public: 
            Uint16 current_page = 0;

            Pages(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            Pages(RenderAgent* agent, const rapidjson::Value& data);
            ~Pages() = default;

            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;

            bool load_page(const std::filesystem::path& layout_file);
            Uint16 switch_page(const Uint16 page_index);
            Uint16 switch_page(const std::string& page_name);
    };

    class VerticalLayout : public Widget {
        private:
        public:
            Uint16 current_entry = 0;

            VerticalLayout(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            VerticalLayout(RenderAgent* agent, const rapidjson::Value& data);
            ~VerticalLayout() = default;

            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
    };

    class MapView : public Widget {
        private:
            Uint32 _mix32(Uint32 x) noexcept;
            Uint32 _range_from_hash(Uint32 hash, Uint8 count) noexcept;
            Uint32 _coord_hash(const TileCoords& coords) noexcept;
            Uint32 _layer_hash(Uint32 hash, Uint8 layer) noexcept;
            std::string _general_actor_id(const std::string& input);
            Uint8 _player_from_id(const std::string& input);
            SDL_Texture* target;
            RenderAgentSprite* selected_tile_sprite;
        public:
            Map* map = nullptr;
            std::vector<RenderAgentSprite*> tile_sprites = std::vector<RenderAgentSprite*>(1, nullptr);
            std::vector<RenderAgentSprite*> actor_sprites = std::vector<RenderAgentSprite*>(1, nullptr);
            std::string atlas_name;
            bool dirty_view = true;
            Uint8 zoom;
            float inverse_zoom = 0.0f;

            MapView(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            MapView(RenderAgent* agent, const rapidjson::Value& data);
            ~MapView() = default;

            bool add_child(std::unique_ptr<Widget> child) override;
            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
            void set_zoom(Uint8 new_zoom) override;
            bool set_map(Map* map);
            void dirty();
    };

    class Text : public Widget {
        private:
        public:
            TTF_Text* text = nullptr;
            TTF_Font* font = nullptr;
            SDL_Color colour = {255, 255, 255, 255};
            bool caching = false;
            RenderAgentSprite* cache_sprite = nullptr;

            Text(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            Text(RenderAgent* agent, const rapidjson::Value& data);
            ~Text();

            bool add_child(std::unique_ptr<Widget> child) override;
            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
            bool set_text(const std::string& text, const std::string& font, SDL_Color colour = {255, 255, 255, 255}, bool caching=true);
            bool update_text(const std::string& new_text);
    };

    using WidgetFactory = std::function<std::unique_ptr<Widget>(RenderAgent*, const rapidjson::Value&)>;
    static std::unordered_map<std::string, WidgetFactory> factories = {
        {"Generic", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<Widget>(agent, data, -1);
        }},
        {"Bubbles", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<Bubbles>(agent, data);
        }},
        {"Pages", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<Pages>(agent, data);
        }},
        {"VerticalLayout", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<VerticalLayout>(agent, data);
        }},
        {"MapView", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<MapView>(agent, data);
        }},
        {"Text", [](RenderAgent* agent, const rapidjson::Value& data) {
            return std::make_unique<Text>(agent, data);
        }}
    };
};