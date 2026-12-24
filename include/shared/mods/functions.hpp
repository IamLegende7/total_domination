#pragma once

#include <variant>
#include <string>
#include "rapidjson/document.h"
#include "rapidjson/rapidjson.h"
#include <sol/sol.hpp>
#include <vector>

class ModFunctionID {
    private:
    public:
        std::string mod_id = "td";
        std::string fun_id = "none";

        ModFunctionID(const std::string& string);
        ModFunctionID(const std::string& mod_id, const std::string& fun_id);
        std::string str() const;
};

struct ModFunctionResponse {
    private:
        int status;
        sol::object value;
    public:
        ModFunctionResponse(int status, sol::object value): status(status), value(std::move(value)) {};
        int get_status() const {
            return status;
        };
        template<typename T>
        T get() const {
            return value.as<T>();
        };
};

enum class FunctionCallEvent {
    None,
    CardPlace,
    CardDraw,
    CardRound,
    ActorSpawn,
    ActorDeath,
    ActorRound
};

struct FunctionCallArgument { // TODO: arrays maybe
    std::variant<std::nullptr_t, std::string, int, float, bool> value = nullptr;
    bool load(const rapidjson::Value& json);
    sol::object get(sol::state& lua) const;
};

struct FunctionCall {
    ModFunctionID id{"td", "none"};
    std::vector<FunctionCallArgument> args = std::vector<FunctionCallArgument>();
    bool load_args(const rapidjson::Value& json);
};