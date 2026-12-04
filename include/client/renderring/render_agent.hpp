#ifndef RENDER_AGENT_HPP
#define RENDER_AGENT_HPP

#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <unordered_map>
#include <vector>
#include <string>
#include <filesystem>
#include <cstdint>
#include <deque>

#include "renderring/agent_datatypes.hpp"
#include "renderring/widgets.hpp"
#include "renderring/animations.hpp"

struct TextureConstructor {
    SDL_Texture* texture;
    int x, y;
};

class RenderAgent {
    private:
        SDL_Renderer* renderer;
        SDL_Texture* target[animation_frames_count] = {nullptr};
        bool dirty[animation_frames_count] = {true};

        std::unordered_map<std::string, RenderAgentTexture> agent_textures;
        std::unordered_map<std::string, RenderAgentSprite> agent_sprites;
        std::unordered_map<std::string, TTF_Font*> fonts;

        std::unique_ptr<Widgets::Widget> root_widget = Widgets::pages_factory();

        std::unordered_map<std::string, Animations::Bezier> active_animations;
    public:
        TTF_TextEngine* text_engine = nullptr;
        std::unordered_map<std::string, Widgets::Widget*> widget_lookup;

        RenderAgent(SDL_Renderer* renderer);
        ~RenderAgent();

        RenderAgent(const RenderAgent&) = delete;
        RenderAgent& operator=(const RenderAgent&) = delete;
        RenderAgent(RenderAgent&&) = delete;
        RenderAgent& operator=(RenderAgent&&) = delete;
        
        bool render(bool clear_renderer=true, SDL_Color clear_colour={26, 26, 26, 255});
        void set_dirty(bool value = true);
        SDL_Renderer* get_renderer();

        // Textures
        bool replace_player_colours(SDL_Surface* surface, const SDL_Color& colour);
        SDL_Texture* load_texture(const std::string& texture, const SDL_Color& player_colour={0,0,0,0}); // registry key (= id) or path
        bool insert_texture(const std::string& id, RenderAgentTexture texture);
        RenderAgentTexture* get_texture(const std::string& id, bool suppress_logs = false);
        void drop_texture(const std::string& id);
        bool add_texture(const std::string& id, const std::string& texture_path);
        SDL_Texture* bake_texture(std::vector<TextureConstructor*> constructors);
        void list_textures(); // For debugging
        bool check_texture_ptr(RenderAgentTexture* ptr); // For debugging
        
        // Atlas
        std::filesystem::path get_png_path(const std::string& name);
        bool find_atlas_pos(RenderAgentTexture* atlas, TextureConstructor* constructor);
        bool bake_atlas(const std::string& atlas_name, const std::vector<std::string> texture_names, const SDL_Color& player_colour={0,0,0,0}, uint8_t player_num=0);
        bool add_to_atlas(const std::string& atlas_name, const std::string& texture_name, const SDL_Color& player_colour={0,0,0,0}, uint8_t player_num=0);

        // Sprites
        RenderAgentSprite* get_sprite(const std::string& id, bool suppress_logs = false);
        bool add_sprite(const std::string& id, const std::string& texture_id, const SDL_Rect& rect, const std::filesystem::path& sprite_sheet_path);
        void list_sprites(); // For debugging
        bool check_sprite_ptr(RenderAgentSprite* ptr); // For debugging

        // Text
        TTF_Font* get_font(const std::string& font_name, bool suppress_logs = false);
        bool add_font(const std::string& font_name, const std::filesystem::path& font_path, const float font_size);

        // Widgets
        // TODO: load_page function
        Widgets::Widget* get_widget(const std::string& id, bool suppress_logs=false);

        // Animations
        void bezier(const std::string& id, Animations::Bezier&& animation);
        Animations::Bezier* get_animation(const std::string& id, bool suppress_logs=false);
        void step_animations();
};

#endif