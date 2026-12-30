#pragma once

#include <toml.hpp>
#include <variant>
#include <string>
#include <filesystem>
#include <vector>
#include <type_traits>
#include <map>

#include "utils/logger.hpp"

class Setting {
    private:
        std::variant<bool, int, float, std::string, std::filesystem::path, std::vector<Setting>> value;

    public:
        Setting() {}
        template<typename T>
        Setting(T value): value(value) {}
        template<typename T>
        Setting(const toml::value& file, const std::string& category, const std::string& value_id, T default_value) {
            load<T>(file, category, value_id, default_value);
        }

        template<typename T>
        void set(T value) {
            this->value = std::move(value);
        }

        template<typename T>
        bool load(const toml::value& file, const std::string& category, const std::string& value_id) {
            try {
                value = toml::find<T>(file, category, value_id);
            } catch (const toml::exception& err) {
                LOG(LogLevel::Warning, "Could not load \"%s\" in \"%s\": %s", value_id.c_str(), category.c_str(), err.what());
                return false;
            }
            return true;
        }

        template<typename T>
        T get() {
            try {
                return std::get<T>(value);
            } catch (const std::bad_variant_access&) {
                LOG(LogLevel::Error, "Type mismatch: Expected \"%s\", returning default.", typeid(T).name());
                return T{};
            }
        }
};

namespace toml {
    template<>
    struct from<Setting> {
        static Setting from_toml(const toml::value& value) {
            Setting setting;
            if (value.is_boolean())
                setting.set(value.as_boolean());
            else if (value.is_integer())
                setting.set(static_cast<int>(value.as_integer()));
            else if (value.is_floating())
                setting.set(static_cast<float>(value.as_floating()));
            else if (value.is_string())
                setting.set(value.as_string());
            else if (value.is_array()) {
                std::vector<Setting> settings;
                for (const auto& item : value.as_array())
                    settings.emplace_back(toml::get<Setting>(item));
                setting.set(std::move(settings));
            }

            return setting;
        }
    };

    template<>
    struct from<std::filesystem::path> {
        static std::filesystem::path from_toml(const toml::value& value) {
            return std::filesystem::path(value.as_string());
        }
    };
}

class SettingsMap {
    std::map<std::string, Setting> data;

    template<typename T>
    T get(const std::string& value_id) {
        auto itr = data.find(value_id);
        if (itr == data.end()) {
            LOG(LogLevel::Warning, "Could not get Setting from SettingsMap: value_id \"%s\" not found", value_id.c_str());
            return T{};
        }
        return itr->second.get<T>();
    }
};