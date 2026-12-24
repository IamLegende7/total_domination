#include <variant>
#include <string>
#include "rapidjson/document.h"
#include "rapidjson/rapidjson.h"
#include <sol/sol.hpp>

#include "mods/functions.hpp"

#include "utils/logger.hpp"

bool FunctionCallArgument::load(const rapidjson::Value& json) {
    if (json.IsString()) {
        value = json.GetString();
        return true;
    } else if (json.IsInt()) {
        value = json.GetInt();
        return true;
    } else if (json.IsFloat()) {
        value = json.GetFloat();
        return true;
    } else if (json.IsBool()) {
        value = json.GetBool();
        return true;
    }
    value = nullptr;
    LOG(LogLevel::Warning, "Could not load FunctionCallArgument: is not of any valid type!");
    return false;
}

sol::object FunctionCallArgument::get(sol::state& lua) const {
    if (std::holds_alternative<std::string>(value)) {
        return sol::make_object(lua, std::get<std::string>(value));
    } else if (std::holds_alternative<int>(value)) {
        return sol::make_object(lua, std::get<int>(value));
    } else if (std::holds_alternative<float>(value)) {
        return sol::make_object(lua, std::get<float>(value));
    } else if (std::holds_alternative<bool>(value)) {
        return sol::make_object(lua, std::get<bool>(value));
    }
    LOG(LogLevel::Warning, "Could not get FunctionCallArgument: is not of any valid type!");
    return sol::nil;
}

bool FunctionCall::load_args(const rapidjson::Value& json) {
    if (!json.IsArray())
        return false;
    FunctionCallArgument arg;
    for (rapidjson::SizeType i = 0; i < json.Size(); i++) {
        if (arg.load(json[i]))
            args.push_back(arg);
    }
    return true;
}