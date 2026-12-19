#include <SDL3/SDL_stdinc.h>
#include <string>
#include <numeric>
#include <algorithm>

#include "player.hpp"
#include "actors.hpp"
#include "registry.hpp"
#include "map.hpp"

#include "utils/logger.hpp"
#include "utils/json.hpp"

Player::Player(Map* map, const std::string& name, const SDL_Color& colour) {
    this->number = static_cast<Uint8>(map->players.size());
    this->name = name;
    this->faction = "td:human";
    //this->faction = "td:none";
    this->colour = colour;
    actor_handler = new ActorHandler(this, map);
    for (auto& [key, value] : REGISTRY->get_category("resources")) {
        resources[key] = 0;
    }
}

Player::~Player() {}

int* Player::get_resource(const std::string& resource_id, bool suppress_logs) {
    for (auto& [key, value] : resources) {
        if (key == resource_id)
            return &value;
    }

    if (!suppress_logs)
        LOG(LogLevel::Warning, "Requested nonexistent resource \"%s\".", resource_id.c_str());
    return nullptr;
}

bool Player::set_resource(const std::string& resource_id, const int& count) {
    resources[resource_id] = count;
    LOG(LogLevel::Debug, "Resource \"%s\" is now of count %d", resource_id.c_str(), count);
    return true;
}