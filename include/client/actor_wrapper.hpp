#pragma once

#include <SDL3/SDL_stdinc.h>
#include <string>
#include <unordered_map>

#include "actors.hpp"
#include "renderring/render_agent.hpp"
#include "utils/logger.hpp"

class ActorHandlerWrapper : public ActorHandler {
    private:
        RenderAgent* agent = nullptr;
        std::unordered_map<ActorInstance*, RenderAgentEntity*> entity_mapping;
    public:
        ActorHandlerWrapper(RenderAgent* agent, const SDL_Color& player_colour, Uint8 player_num);

        bool load_actor(const std::string& id) override;
        ActorInstance* spawn_actor(const std::string& id, const int& col, const int& row, const bool ignore_occupied=false) override;
        bool delete_instance(const std::string& id) override;
        RenderAgentEntity* get_instance_entity(ActorInstance* instance);
};