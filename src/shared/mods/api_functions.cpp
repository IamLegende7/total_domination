#include <sol/sol.hpp>
#include <string>
#include <filesystem>
#include <tuple>

#include "mods/mods.hpp"

#include "registry.hpp"
#include "map.hpp"
#include "player.hpp"

#include "utils/logger.hpp"
#include "utils/json.hpp"

#include "settings/locations.hpp"

namespace ModAPI {
    void log(const std::string& mod_id, int log_level, const std::string& message) {
        internal_log(log_level, std::string("[mod:")+mod_id+"] "+message);
    };

    int include(Mod* mod, sol::state& lua, const std::string &path) {
        if (!MOD_SERVER->check_path(mod->path, path)) {
            LOG(LogLevel::Error, "Could not include \"%s\": Path is not allowed by the Lua sandbox", std::filesystem::path(path).u8string().c_str());
            return 1;
        }
        std::tuple<sol::object, sol::object> ret = MOD_SERVER->load_file(std::filesystem::path(path));
        if (std::get<0>(ret) == sol::nil) {
            LOG(LogLevel::Error, "Could not include \"%s\": %s", std::filesystem::path(path).u8string().c_str(), std::get<1>(ret).as<std::string>().c_str());
            return 1;
        }

        sol::protected_function func = std::get<0>(ret);
        func.set_error_handler(lua["error_handler"]);
        mod->env.set_on(func);
        sol::protected_function_result result = func();
        if (result.valid())
            return 0;

        sol::error err = result;
        LOG(LogLevel::Error, "Could not include \"%s\": %s", std::filesystem::path(path).u8string().c_str(), err.what());
        return 1;
    }

    int registry_load_file(const std::string& category, const std::string& path) {
        std::filesystem::path path_obj = replace_locations(std::filesystem::path(path));
        if (!std::filesystem::exists(path_obj)) {
            LOG(LogLevel::Warning, "Could not load registry file \"%s\": does not exist", path_obj.u8string().c_str());
            return 1;
        }
        if (!MOD_SERVER->check_path(LOCATIONS["cwd"].get<std::filesystem::path>(), path_obj)) {
            LOG(LogLevel::Warning, "Could not load registry file \"%s\": path not allowed by sandbox.", path_obj.u8string().c_str());
            return 1;
        }
        if (!REGISTRY->load(category, path_obj))
            return 1;
        return 0;
    };

    int registry_set_value(const std::string& category, const std::string& key, const std::string& value) {
        if (REGISTRY->add(category, key, std::filesystem::path(value)))
            return 1;
        return 0;
    };

    std::string registry_get(const std::string& category, const std::string& key, const std::string& default_value) {
        return REGISTRY->get(category, key, std::filesystem::path(default_value)).u8string();
    };

    int player_get_resource(Uint8 player_num, const std::string& resource_id) {
        if (player_num >= static_cast<Uint8>(MAIN_MAP->players.size())) {
            LOG(LogLevel::Warning, "Could not get resource \"%s\" of player %u: player num out of bounds (%zu)", resource_id.c_str(), player_num, MAIN_MAP->players.size());
            return -1;
        }
        return MAIN_MAP->players[player_num]->get_resource(resource_id);
    };

    int player_set_resource(Uint8 player_num, const std::string& resource_id, int value) {
        if (player_num >= static_cast<Uint8>(MAIN_MAP->players.size())) {
            LOG(LogLevel::Warning, "Could not set resource \"%s\" of player %u: player num out of bounds (%zu)", resource_id.c_str(), player_num, MAIN_MAP->players.size());
            return 1;
        }
        if (!MAIN_MAP->players[player_num]->set_resource(resource_id, value))
            return 1;
        return 0;
    };

    std::string player_get_faction(Uint8 player_num) {
        if (player_num >= static_cast<Uint8>(MAIN_MAP->players.size())) {
            LOG(LogLevel::Warning, "Could not get faction of player %u: player num out of bounds (%zu)", player_num, MAIN_MAP->players.size());
            return "td:none";
        }
        return MAIN_MAP->players[player_num]->faction;
    };

    std::tuple<int, int> actor_get_pos(const std::string& instance_uuid) {
        ActorInstance* instance = nullptr;
        for (std::size_t player_num = 0; player_num < MAIN_MAP->players.size(); ++player_num) {
            instance = MAIN_MAP->players[player_num]->actor_handler->get_instance(UUID4(instance_uuid), true);
            if (instance)
                break;
        }
        if (!instance) {
            LOG(LogLevel::Warning, "Could not get position of actor instance \"%s\": instance not found", instance_uuid.c_str());
            return std::make_tuple(-1, -1);
        }
        return std::make_tuple(instance->coords.x, instance->coords.y);
    };

    int actor_get_owner(const std::string& instance_uuid) {
        ActorInstance* instance = nullptr;
        for (std::size_t player_num = 0; player_num < MAIN_MAP->players.size(); ++player_num) {
            instance = MAIN_MAP->players[player_num]->actor_handler->get_instance(UUID4(instance_uuid), true);
            if (instance)
                return static_cast<int>(player_num);
        }
        LOG(LogLevel::Warning, "Could not get owner of actor instance \"%s\": instance not found", instance_uuid.c_str());
        return -1;
    };

    int actor_spawn(const std::string& actor_id, int owner, int row, int col, bool ignore_occupied) {
        if (owner >= static_cast<int>(MAIN_MAP->players.size())) {
            LOG(LogLevel::Warning, "Could not spawn actor \"%s\" with owner player %d: player num out of bounds (%zu)", actor_id.c_str(), owner, MAIN_MAP->players.size());
            return 1;
        }
        if (!MAIN_MAP->players[owner]->actor_handler->spawn_actor(actor_id, TileCoords{static_cast<Uint32>(row), static_cast<Uint32>(col)}, ignore_occupied))
            return 1;
        return 0;
    };

    int actor_construct(const std::string& actor_id, int owner, int row, int col, bool ignore_occupied) {
        if (owner >= static_cast<int>(MAIN_MAP->players.size())) {
            LOG(LogLevel::Warning, "Could not construct actor \"%s\" with owner player %d: player num out of bounds (%zu)", actor_id.c_str(), owner, MAIN_MAP->players.size());
            return 1;
        }
        if (!MAIN_MAP->players[owner]->actor_handler->construct_actor(actor_id, TileCoords{static_cast<Uint32>(row), static_cast<Uint32>(col)}, ignore_occupied))
            return 1;
        return 0;
    }

    int actor_delete(const std::string& instance_uuid) {
        ActorInstance* instance = nullptr;
        std::size_t plnum;
        for (std::size_t player_num = 0; player_num < MAIN_MAP->players.size(); ++player_num) {
            instance = MAIN_MAP->players[player_num]->actor_handler->get_instance(UUID4(instance_uuid), true);
            if (instance) {
                plnum = player_num;
                break;
            }
        }
        if (!instance) {
            LOG(LogLevel::Warning, "Could not delete actor instance \"%s\": instance not found", instance_uuid.c_str());
            return 1;
        }
        if (!MAIN_MAP->players[plnum]->actor_handler->delete_instance(instance->uuid))
            return 1;
        return 0;
    };
};