#pragma once

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <deque>
#include <memory>
#include <string>
#include <functional>
#include <unordered_map>

#include "utils/json.hpp"

#include "renderring/agent_datatypes.hpp"

#include "map.hpp"

class RenderAgent;

enum class Anchor {
    top_left,
    bottom_left,
    top_right,
    bottom_right,
    middle
};

namespace Widgets {
    struct Widget;

    using Factory = std::function<std::unique_ptr<Widget>()>;
    inline std::unique_ptr<Widget> load_widget(rapidjson::Value& data);

    struct Widget {
        RenderAgent* agent;
        std::string id;
        float x_ratio, y_ratio;
        float width_ratio, height_ratio;
        Sint32 max_children;
        std::deque<std::unique_ptr<Widget>> children;
        Uint8 zoom;

        Widget(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio, Sint32 max_children);
        virtual ~Widget() = default;

        Widget(const Widget&) = delete;
        Widget& operator=(const Widget&) = delete;

        Widget(Widget&&) = delete;
        Widget& operator=(Widget&&) = delete;

        virtual bool add_child(std::unique_ptr<Widget> child);
        virtual bool render(SDL_Renderer* renderer, int x, int y, int width, int height);
        virtual void set_zoom(Uint8 new_zoom);
    };
    inline std::unique_ptr<Widget> widget_factory() {
        return std::make_unique<Widget>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f, -1);
    };

    struct Bubbles : public Widget {
        Bubbles(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
        ~Bubbles() = default;

        bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
    };
    inline std::unique_ptr<Widget> bubbles_factory() {
        return std::make_unique<Bubbles>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f);
    };

    struct Pages : public Widget {
        private:
            
        public: 
            Uint16 current_page = 0;
            std::unordered_map<std::string, Uint16> page_name_mapping;

            Pages(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
            ~Pages() = default;

            bool add_child(std::unique_ptr<Widget> child) override;
            bool add_child(std::unique_ptr<Widget> child, const std::string& page_name = "page:none");
            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;

            bool load_page(const std::string& page_name, const std::filesystem::path& layout_file);
            Uint16 switch_page(const Uint16 page_index);
            Uint16 switch_page(const std::string& page_name);
    };
    inline std::unique_ptr<Widget> pages_factory() {
        return std::make_unique<Pages>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f);
    };

    struct VerticalLayout : public Widget {
        Uint16 current_entry = 0;

        VerticalLayout(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio);
        ~VerticalLayout() = default;

        bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
    };
    inline std::unique_ptr<Widget> vertical_layout_factory() {
        return std::make_unique<VerticalLayout>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f);
    };

    struct MapView : public Widget {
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
            ~MapView() = default;

            bool add_child(std::unique_ptr<Widget> child) override;
            bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
            void set_zoom(Uint8 new_zoom) override;
            bool set_map(Map* map);
            void dirty();
    };
    inline std::unique_ptr<Widget> map_view_factory() {
        return std::make_unique<MapView>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f);
    };

    struct Text : public Widget {
        TTF_Text* text = nullptr;
        TTF_Font* font = nullptr;
        SDL_Color colour = {255, 255, 255, 255};
        bool caching = false;
        RenderAgentSprite* cache_sprite = nullptr;

        Text(RenderAgent* agent, const std::string& id, float x_ratio, float y_ratio, float width_ratio, float height_ratio):
            Widget(agent, id, x_ratio, y_ratio, width_ratio, height_ratio, 0) {};
        ~Text();

        bool add_child(std::unique_ptr<Widget> child) override;
        bool render(SDL_Renderer* renderer, int x, int y, int width, int height) override;
        bool set_text(const std::string& text, const std::string& font, SDL_Color colour = {255, 255, 255, 255}, bool caching=true);
        bool update_text(const std::string& new_text);
    };
    inline std::unique_ptr<Widget> text_factory() {
        return std::make_unique<Text>(nullptr, "widget:none", 0.0f, 0.0f, 1.0f, 1.0f);
    };


    const inline std::unordered_map<std::string, Factory> factories{
        {"Generic", widget_factory},
        {"Bubbles", bubbles_factory},
        {"Pages", pages_factory},
        {"VerticalLayout", vertical_layout_factory},
        {"MapView", map_view_factory},
        {"Text", text_factory}
    };
};