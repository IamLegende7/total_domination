#include <sol/sol.hpp>
#include <SDL3/SDL_stdinc.h>
#include <string>
#include <filesystem>
#include "rapidjson/document.h"

#include "mods/mods.hpp"
#include "mods/functions.hpp"

#include "utils/logger.hpp"
#include "utils/json.hpp"

ModFunctionID::ModFunctionID(const std::string& string) {
    auto itr = string.find(':');
    if (itr == std::string::npos)
        return;
    mod_id = string.substr(0, itr);
    fun_id = string.substr(itr+1);
}

ModFunctionID::ModFunctionID(const std::string& mod_id, const std::string& fun_id): mod_id(mod_id), fun_id(fun_id) {};

std::string ModFunctionID::str() const {
    return mod_id+":"+fun_id;
}

Mod::Mod(sol::state& lua, const std::filesystem::path& path): path(path) {
    if (!std::filesystem::exists(path/"mod.jsonc")) {
        LOG(LogLevel::Error, "Could not load mod at \"%s\": \"%s\" does not exist.", path.u8string().c_str(), (path/"mod.jsonc").u8string().c_str());
        return;
    }
    rapidjson::Document doc = open_json(path/"mod.jsonc");
    if (!doc.HasMember("id") && !doc["id"].IsString()) {
        LOG(LogLevel::Error, "Could not load mod at \"%s\": object \"id\" is not of correct type (expected string).", path.u8string().c_str());
        return;
    }
    mod_id = doc["id"].GetString();


    env = sol::environment(lua, sol::create);
    env["_G"] = env;

    for (const auto &name : whitelisted) {
        env[name] = lua[name];
    }

    for (const auto &name : safe_libraries) {
        sol::table copy(lua, sol::create);
        sol::table original = lua[name];

        for (const auto &pair : original) {
            copy[pair.first] = pair.second;
        }
        env[name] = copy;
    }


    // API
    sol::table api = lua.create_table();
    api["mod_id"] = mod_id;

    api.set_function("log", [id = mod_id](int log_level, const std::string& message) {
        ModAPI::log(id, log_level, message);
    });
    sol::table log_level = lua.create_table();
    log_level["Debug"]    = static_cast<int>(LogLevel::Debug);
    log_level["Info"]     = static_cast<int>(LogLevel::Info);
    log_level["Warning"]  = static_cast<int>(LogLevel::Warning);
    log_level["Error"]    = static_cast<int>(LogLevel::Error);
    log_level["Critical"] = static_cast<int>(LogLevel::Critical);
    api["LogLevel"] = log_level;

    api.set_function("include", [mod = this, &lua](const std::string& include_path) {
        return ModAPI::include(mod, lua, mod->path/include_path);
    });
    api.set_function("next_round", ModAPI::next_round);

    sol::table registry = lua.create_table();
    registry.set_function("load_file", ModAPI::registry_load_file);
    registry.set_function("set_value", ModAPI::registry_set_value);
    registry.set_function("get", ModAPI::registry_get);
    api["registry"] = registry;

    sol::table player = lua.create_table();
    player.set_function("get_resource", ModAPI::player_get_resource);
    player.set_function("set_resource", ModAPI::player_set_resource);
    player.set_function("get_faction", ModAPI::player_get_faction);
    api["player"] = player;

    sol::table actor = lua.create_table();
    actor.set_function("get_pos", ModAPI::actor_get_pos);
    actor.set_function("get_owner", ModAPI::actor_get_owner);
    actor.set_function("spawn", ModAPI::actor_spawn);
    actor.set_function("construct", ModAPI::actor_construct);
    actor.set_function("delete", ModAPI::actor_delete);
    api["actor"] = actor;

    sol::table widget = lua.create_table();
    widget.set_function("map_view_get_selected", ModAPI::widgets_map_view_get_selected);
    widget.set_function("map_view_set_selected", ModAPI::widgets_map_view_set_selected);
    api["widget"] = widget;

    env["api"] = api;


    if (!std::filesystem::exists(path/"init.lua")) {
        LOG(LogLevel::Error, "Could not load mod \"%s\": \"%s\" does not exist.", mod_id.c_str(), (path/"init.lua").u8string().c_str());
        return;
    }
    if (ModAPI::include(this, lua, path/"init.lua") != 0) {
        LOG(LogLevel::Error, "Could not load mod \"%s\": failed to execute init.lua.", mod_id.c_str());
        return;
    }
    ok = true;
}



std::tuple<sol::object, sol::object> ModServer::_load_string(const std::string& str, const std::string& chunkname) {
    if (!str.empty() && str[0] == LUA_SIGNATURE[0]) {
        LOG(LogLevel::Warning, "_load_string() was passed bytecode! As \"%s\"", chunkname);
        return std::make_tuple(sol::nil, sol::make_object(lua, "Bytecode prohibited by Lua sandbox"));
    }

    sol::load_result result = lua.load(str, chunkname, sol::load_mode::text);
    if (result.valid()) {
        sol::function func = result;
        return std::make_tuple(func, sol::nil);
    } else {
        return std::make_tuple(sol::nil, sol::make_object(lua, ((sol::error)result).what()));
    }
}

ModServer::ModServer() {
    lua.open_libraries(
        sol::lib::base,
        sol::lib::coroutine,
        sol::lib::string,
        sol::lib::table,
        sol::lib::math
    );
    lua.set_function("error_handler", [](lua_State* L) -> int {
        const char* error = lua_tostring(L, 1);
        LOG(LogLevel::Warning, "Lua error: %s", error ? error : "unknown error");
        return 1;
    });
}

bool ModServer::load(const std::filesystem::path& path) {
    mods.push_back(Mod(lua, path));
    return mods.back().ok;
}

bool ModServer::check_path(const std::filesystem::path& base_path, const std::filesystem::path& untrusted_path) const {
    if (base_path.empty()) {
        LOG(LogLevel::Debug, "Rejected path \"%s\": base path is empty.", untrusted_path.u8string().c_str());
        return false;
    }
    if (!std::filesystem::exists(untrusted_path)) {
        LOG(LogLevel::Debug, "Rejected path \"%s\": does not exists.", untrusted_path.u8string().c_str());
        return false;
    }

    const auto base = std::filesystem::weakly_canonical(base_path);
    const auto path = std::filesystem::weakly_canonical(untrusted_path);
    auto mismatch = std::mismatch(
        base.begin(), base.end(),
        path.begin(), path.end()
    );

    return mismatch.first == base.end();
}

std::tuple<sol::object, sol::object> ModServer::load_file(const std::filesystem::path& path) {
    return _load_string(open_file(path), std::string("@") + path.u8string());
}

Mod* ModServer::get_mod(const std::string& mod_id, bool suppress_logs) {
    for (Mod& mod : mods) {
        if (mod.mod_id == mod_id)
            return &mod;
    }
    if (!suppress_logs)
        LOG(LogLevel::Warning, "Could not find a loaded mod with id \"%s\"", mod_id.c_str());
    return nullptr;
}

ModFunctionResponse ModServer::execute(const FunctionCall& call) {
    Mod* mod = get_mod(call.id.mod_id);
    if (!mod) {
        LOG(LogLevel::Warning, "Could not execute function (%s): mod \"%s\" not found", call.id.str().c_str(), call.id.mod_id.c_str());
        return ModFunctionResponse{-1, sol::nil};
    }

    sol::optional<sol::protected_function> function = mod->env[call.id.fun_id];
    if (!function) {
        LOG(LogLevel::Warning, "Could not execute function (%s): function \"%s\" is not valid", call.id.str().c_str(), call.id.fun_id.c_str());
        return ModFunctionResponse{-1, sol::nil};
    }

    std::vector<sol::object> args;
    args.reserve(call.args.size());
    for (const FunctionCallArgument& arg : call.args)
        args.push_back(arg.get(lua));

    sol::protected_function_result result = (*function)(sol::as_args(args));
    if (!result.valid()) {
        sol::error err = result;
        LOG(LogLevel::Warning, "Error executing function (%s): %s", call.id.str().c_str(), err.what());
        return ModFunctionResponse{-1, sol::nil};
    }

    if (result.return_count() != 2) {
        LOG(LogLevel::Warning, "Function (%s) returned %d values, expected 2", call.id.str().c_str(), result.return_count());
        return ModFunctionResponse{-1, sol::nil};
    }

    sol::object status = result.get<sol::object>();
    sol::object value = result.get<sol::object>(2);
    if (status.get_type() != sol::type::number) {
        LOG(LogLevel::Warning, "Error executing function (%s): first return value is not of type sol::type::number", call.id.str().c_str());
        return ModFunctionResponse{-1, sol::nil};
    }

    return ModFunctionResponse{status.as<int>(), value};
}