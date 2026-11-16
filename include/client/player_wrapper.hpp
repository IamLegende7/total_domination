#pragma once

#include <SDL3/SDL_pixels.h>
#include <string>
#include <memory>

#include "player.hpp"
#include "actor_wrapper.hpp"
#include "registry.hpp"
#include "renderring/render_agent.hpp"

class PlayerWrapper : public Player {
    public:
        PlayerWrapper(RenderAgent* agent, const int& number, const std::string& name, const std::string& faction, const SDL_Color& colour = {255, 0, 0, 255}): Player(number, name, faction) {
            this->actor_handler = new ActorHandlerWrapper(agent, colour, number);
        }
};