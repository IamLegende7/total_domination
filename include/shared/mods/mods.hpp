#pragma once

#include <sol/sol.hpp>
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <filesystem>
#include <vector>
#include <deque>
#include <utility>

#include "mods/functions.hpp"

#include "utils/logger.hpp"

class Mod {
    private:
        const std::vector<std::string> whitelisted = {
            "assert",
			"error",
			"pcall",
            "xpcall",
			"select",
			"tonumber",
			"tostring",
			"type",
            "next",
            "ipairs",
			"pairs",
			"unpack",
			"_VERSION",

            // Required for implementing classes
			"rawequal",
			"rawget",
			"rawset",
            "setmetatable",
            "getmetatable" //< Used to extend string class
        };
        const std::vector<std::string> safe_libraries = {
            "coroutine", "string", "table", "math"
        };
    public:
        std::filesystem::path path;
        std::string mod_id;
        sol::environment env;
        bool ok = false;

        Mod(sol::state& lua, const std::filesystem::path& path);
};

class ModServer {
    private:
        sol::state lua;
        std::deque<Mod> mods;

        std::tuple<sol::object, sol::object>  _load_string(const std::string &str, const std::string &chunkname);
    public:
        ModServer();
        bool load(const std::filesystem::path& path);
        bool check_path(const std::filesystem::path& base_path, const std::filesystem::path& untrusted_path) const;
        std::tuple<sol::object, sol::object> load_file(const std::filesystem::path& path);
        Mod* get_mod(const std::string& mod_id, bool suppress_logs=false);

        template<typename... Args>
        ModFunctionResponse execute(const ModFunctionID& func_id, Args&&... args) {
            Mod* mod = get_mod(func_id.mod_id);
            if (!mod) {
                LOG(LogLevel::Warning, "Could not execute function (%s): mod \"%s\" not found", func_id.str().c_str(), func_id.mod_id.c_str());
                return ModFunctionResponse{-1, sol::nil};
            }

            sol::optional<sol::protected_function> function = mod->env[func_id.fun_id];
            if (!function) {
                LOG(LogLevel::Warning, "Could not execute function (%s): function \"%s\" is not valid", func_id.str().c_str(), func_id.fun_id.c_str());
                return ModFunctionResponse{-1, sol::nil};
            }

            sol::protected_function_result result = (*function)(std::forward<Args>(args)...);
            if (!result.valid()) {
                sol::error err = result;
                LOG(LogLevel::Warning, "Error executing function (%s): %s", func_id.str().c_str(), err.what());
                return ModFunctionResponse{-1, sol::nil};
            }

            if (result.return_count() != 2) {
                LOG(LogLevel::Warning, "Function (%s) returned %d values, expected 2", func_id.str().c_str(), result.return_count());
                return ModFunctionResponse{-1, sol::nil};
            }

            sol::object status = result.get<sol::object>();
            sol::object value = result.get<sol::object>(2);
            if (status.get_type() != sol::type::number) {
                LOG(LogLevel::Warning, "Error executing function (%s): first return value is not of type sol::type::number", func_id.str().c_str());
                return ModFunctionResponse{-1, sol::nil};
            }

            return ModFunctionResponse{status.as<int>(), value};
        };
        ModFunctionResponse execute(const FunctionCall& call);
};

namespace ModAPI {
    void log(const std::string& mod_id, int log_level, const std::string& message);
    int include(Mod* mod, sol::state& lua, const std::string& path);
    void next_round();

    int registry_load_file(const std::string& category, const std::string& path);
    int registry_set_value(const std::string& category, const std::string& key, const std::string& value);
    std::string registry_get(const std::string& category, const std::string& key, const std::string& default_value="none");

    int player_get_resource(Uint8 player_num, const std::string& resource_id);
    int player_set_resource(Uint8 player_num, const std::string& resource_id, int value);
    std::string player_get_faction(Uint8 player_num);

    std::tuple<int, int> actor_get_pos(const std::string& instance_uuid);
    int actor_get_owner(const std::string& instance_uuid);
    int actor_spawn(const std::string& actor_id, int owner, int row, int col, bool ignore_occupied);
    int actor_construct(const std::string& actor_id, int owner, int row, int col, bool ignore_occupied);
    int actor_delete(const std::string& instance_uuid);

    std::tuple<int, int> widgets_map_view_get_selected(const std::string& widget_id);
    int widgets_map_view_set_selected(const std::string& widget_id, int x, int y);
};

inline ModServer* MOD_SERVER = nullptr;