#pragma once

#include <SDL3/SDL.h>
#include <vector>
#include <string>
#include <array>

inline constexpr int animation_frames_count = 12;

struct RenderAgentTexture {
    SDL_Texture* texture = nullptr;
    int size = -1; // If the texture is an atlas, this will be positive (see RenderAgent::_find_atlas_pos())
    std::vector<int> rows_x = std::vector<int>();
    std::vector<int> rows_h = std::vector<int>();
};

struct RenderAgentSprite {
    std::string name;
    RenderAgentTexture* texture;
    SDL_Rect rect{0, 0, 32, 32};
    std::vector<std::array<Uint8, animation_frames_count>> animations = std::vector<std::array<Uint8, animation_frames_count>>();
};