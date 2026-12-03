#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#include <filesystem>

#include "utils/logger.hpp"
#include "renderring/render_agent.hpp"

TTF_Font* RenderAgent::get_font(const std::string& font_name, bool suppress_logs) {
    auto it = fonts.find(font_name);
    if (it != fonts.end()) {
        return it->second;
    }
    if (!suppress_logs)
        LOG(LogLevel::Warning, "Requested non-existent font \"%s\"", font_name.c_str());
    return nullptr;
}

bool RenderAgent::add_font(const std::string& font_name, const std::filesystem::path& font_path, const float font_size) {
    if (get_font(font_name, true) != nullptr) {
        LOG(LogLevel::Error, "Tried adding font \"%s\" but a font with the same name already exists.", font_name.c_str());
        return false;
    }
    const std::string font_path_str = font_path.u8string();
    fonts[font_name] = TTF_OpenFont(font_path_str.c_str(), font_size);
    LOG(LogLevel::Info, "Added new font \"%s\" from file \"%s\".", font_name.c_str(), font_path_str.c_str());
    return true;
}