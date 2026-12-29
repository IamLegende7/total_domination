#ifndef ACTORS_HPP
#define ACTORS_HPP

#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <deque>

#include "rapidjson/document.h"
#include "rapidjson/rapidjson.h"

#include "utils/coordinates.hpp"
#include "utils/uuid.hpp"

#include "mods/mods.hpp"
#include "mods/functions.hpp"

struct Actor {
    std::string id;
    std::string name;
    std::string type;
    Uint32 sprite;
    Uint16 max_hp;
    Uint16 movement_speed = 0;
    Uint16 attack_value = 0, defence_value = 0;
    std::unordered_map<FunctionCallEvent, std::vector<FunctionCall>> functions = {};
};

struct ActorInstance {
    UUID4 uuid;
    Actor* parent;
    Uint8 owner;
    Uint16 hp, max_hp;
    Uint16 movement_speed;
    Uint16 attack_value, defence_value;
    TileCoords coords;
};

class Player;
class Map;

class ActorHandler {
    private:
        Player* player = nullptr;
        Map* map = nullptr;
        std::deque<Actor> actors;
        std::deque<ActorInstance> instances;
    public:
        ActorHandler(Player* player, Map* map);
        ~ActorHandler();

        // Actors
        bool load_actor(const std::string& id);
        Actor* get_actor(const std::string& id, bool suppress_logs=false);

        // ActorInstances
        bool spawn_actor(const std::string& id, const TileCoords& coords, const bool ignore_occupied=false);               // These two functions execute the "ActorSpawn" function call(s)
        bool spawn_actor(Uint8 id_index,        const TileCoords& coords, const bool ignore_occupied=false);
        ActorInstance* construct_actor(const std::string& id, const TileCoords& coords, const bool ignore_occupied=false); // The underlying function that actually builds the instance
        bool delete_instance(const UUID4& uuid);
        ActorInstance* get_instance(const UUID4& uuid, bool suppress_logs=false);
        int get_instance_index(const UUID4& uuid, bool suppress_logs=true);

        // Actor functions
        bool round();
};

#endif