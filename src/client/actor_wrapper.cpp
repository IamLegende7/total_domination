#include <SDL3/SDL_stdinc.h>

#include "actors.hpp"
#include "renderring/render_agent.hpp"
#include "utils/logger.hpp"
#include "map.hpp"

#include "actor_wrapper.hpp"

ActorHandlerWrapper::ActorHandlerWrapper(RenderAgent* agent, const SDL_Color& player_colour, Uint8 player_num): ActorHandler(player_colour, player_num), agent(agent) {}

bool ActorHandlerWrapper::load_actor(const std::string& id) {
    if (!ActorHandler::load_actor(id))
        return false;
    bool atlas_status;
    if (!agent->get_texture("atlas:actors", true))
        atlas_status = agent->bake_atlas("atlas:actors", std::vector<std::string>(1, id), player_colour, player_num);
    else
        atlas_status = agent->add_to_atlas("atlas:actors", id, player_colour, player_num);
    if (!atlas_status) {
        LOG(LogLevel::Error, "Failed to add texture \"%s\", to atlas \"atlas:actors\".", id.c_str());
        return false;
    }
    return true;
}

ActorInstance* ActorHandlerWrapper::spawn_actor(const std::string& id, const int& col, const int& row, const bool ignore_occupied) {
    ActorInstance* instance = ActorHandler::spawn_actor(id, col, row, ignore_occupied);
    if (!instance)
        return nullptr;

    MapTile* tile = MAIN_MAP->get_tile(col, row);
    Actor* parent = instance->parent;
    int quadtree_x, quadtree_y, quadtree_w, quadtree_h;
    int x = (16*(col-row));
    int y = (11*(row+col)-(16*(tile->height-1)))-11;
    int w = agent->get_sprite(parent->sprite)->animations[0].texture_rects[0].w;
    int h = agent->get_sprite(parent->sprite)->animations[0].texture_rects[0].h;
    agent->get_dimensions(quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    if (x <= quadtree_x) {
        LOG(LogLevel::Debug, "Adjusting Quadtree X..");
        agent->set_dimensions(x, quadtree_y, (quadtree_x-x)+quadtree_w, quadtree_h);
        agent->get_dimensions(quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    }
    if (y <= quadtree_y) {
        LOG(LogLevel::Debug, "Adjusting Quadtree Y..");
        agent->set_dimensions(quadtree_x, y, quadtree_w, (quadtree_y-y)+quadtree_h);
        agent->get_dimensions(quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    }
    if (x+w >= quadtree_x+quadtree_w) {
        LOG(LogLevel::Debug, "Adjusting Quadtree W..");
        agent->set_dimensions(quadtree_x, quadtree_y, x+w-quadtree_x, quadtree_h);
        agent->get_dimensions(quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    }
    if (y+h >= quadtree_y+quadtree_h) {
        LOG(LogLevel::Debug, "Adjusting Quadtree H..");
        agent->set_dimensions(quadtree_x, quadtree_y, quadtree_w, y+h-quadtree_y);
        agent->get_dimensions(quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    }
    //LOG(LogLevel::Debug, "Dimensions: x: %d, y: %d, w: %d, h: %d", quadtree_x, quadtree_y, quadtree_w, quadtree_h);
    int layer = ((MAIN_MAP->cols-1)*row) + (col) + 1;
    RenderAgentEntity* entity = agent->add_entity(parent->sprite, 0, x, y, layer, 0, (parent->movement_speed > 0), true);
    entity_mapping[instance] = entity;
    agent->set_dirty();

    return instance;
}

bool ActorHandlerWrapper::delete_instance(const std::string& id) {
    ActorInstance* instance = get_instance(id);
    if (!instance) {
        LOG(LogLevel::Warning, "Tried to delete a non-existand instance with id \"%s\"", id.c_str());
        return true;
    }
    agent->delete_entity(get_instance_entity(instance));
    entity_mapping.erase(instance);
    return ActorHandler::delete_instance(id);
}

RenderAgentEntity* ActorHandlerWrapper::get_instance_entity(ActorInstance* instance) {
    if (!instance)
        return nullptr;
    for (auto& [key, value] : entity_mapping) {
        if (key == instance)
            return value;
    }
    return nullptr;
}