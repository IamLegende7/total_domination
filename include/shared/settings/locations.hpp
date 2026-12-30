#pragma once

#include <toml.hpp>
#include <SDL3/SDL.h>
#include <filesystem>

#include "utils/config.hpp"
#include "utils/logger.hpp"

inline std::filesystem::path replace_locations(const std::filesystem::path& input_path);

struct LocationSettingsMainDirs {
    Setting data_dir{std::filesystem::path("$cwd$/data")};
    Setting config_dir{std::filesystem::path("$data_dir$/config")};
    Setting resource_dir{std::filesystem::path("$cwd$/resources")};

    void init(const toml::value& file) {
        data_dir.load<std::filesystem::path>(file, "MainDirs", "data_dir");
        config_dir.load<std::filesystem::path>(file, "MainDirs", "config_dir");
        resource_dir.load<std::filesystem::path>(file, "MainDirs", "resource_dir");

        data_dir.set(replace_locations(data_dir.get<std::filesystem::path>()));
        config_dir.set(replace_locations(config_dir.get<std::filesystem::path>()));
        resource_dir.set(replace_locations(resource_dir.get<std::filesystem::path>()));
    }
};

struct LocationSettingsMaps {
    Setting map_dir{std::filesystem::path("$resource_dir$/maps")};

    void init(const toml::value& file) {
        map_dir.load<std::filesystem::path>(file, "Maps", "map_dir");

        map_dir.set(replace_locations(map_dir.get<std::filesystem::path>()));
    }
};

struct LocationSettingsTextures {
    Setting texture_dir{std::filesystem::path("$resource_dir$/textures")};
    Setting texturepack_dir{std::filesystem::path("$resource_dir$/texturepacks")};
    Setting missing_texture{std::filesystem::path("$resource_dir$/missing.png")};
    Setting missing_texture_tile{std::filesystem::path("$resource_dir$/tiles/missing.png")};

    void init(const toml::value& file) {
        texture_dir.load<std::filesystem::path>(file, "Textures", "texture_dir");
        texturepack_dir.load<std::filesystem::path>(file, "Textures", "texturepack_dir");
        missing_texture.load<std::filesystem::path>(file, "Textures", "missing_texture");
        missing_texture_tile.load<std::filesystem::path>(file, "Textures", "missing_texture_tile");

        texture_dir.set(replace_locations(texture_dir.get<std::filesystem::path>()));
        texturepack_dir.set(replace_locations(texturepack_dir.get<std::filesystem::path>()));
        missing_texture.set(replace_locations(missing_texture.get<std::filesystem::path>()));
        missing_texture_tile.set(replace_locations(missing_texture_tile.get<std::filesystem::path>()));
    }
};

struct LocationSettingsLogging {
    Setting log_dir{std::filesystem::path("$data_dir$/logs")};
    Setting log_file{std::filesystem::path("$log_dir$/current.log")};
    Setting log_crash_dir{std::filesystem::path("$log_dir$/crashes")};

    void init(const toml::value& file) {
        log_dir.load<std::filesystem::path>(file, "Logging", "log_dir");
        log_file.load<std::filesystem::path>(file, "Logging", "log_file");
        log_crash_dir.load<std::filesystem::path>(file, "Logging", "log_crash_dir");

        log_dir.set(replace_locations(log_dir.get<std::filesystem::path>()));
        log_file.set(replace_locations(log_file.get<std::filesystem::path>()));
        log_crash_dir.set(replace_locations(log_crash_dir.get<std::filesystem::path>()));
    }
};

struct LocationSettingsMods {
    Setting mod_dir{std::filesystem::path("$resource_dir$/mods")};

    void init(const toml::value& file) {
        mod_dir.load<std::filesystem::path>(file, "Mods", "mod_dir");

        mod_dir.set(replace_locations(mod_dir.get<std::filesystem::path>()));
    }
};

struct LocationSettingsActors {
    Setting actor_dir{std::filesystem::path("$resource_dir$/actors")};

    void init(const toml::value& file) {
        actor_dir.load<std::filesystem::path>(file, "Actors", "actor_dir");

        actor_dir.set(replace_locations(actor_dir.get<std::filesystem::path>()));
    }
};

struct LocationSettingsCards {
    Setting deck_dir{std::filesystem::path("$resource_dir$/decks")};
    Setting card_constructor{std::filesystem::path("$texture_dir$/cards/front.jsonc")};

    void init(const toml::value& file) {
        deck_dir.load<std::filesystem::path>(file, "Cards", "deck_dir");
        card_constructor.load<std::filesystem::path>(file, "Cards", "card_constructor");

        deck_dir.set(replace_locations(deck_dir.get<std::filesystem::path>()));
        card_constructor.set(replace_locations(card_constructor.get<std::filesystem::path>()));
    }
};

struct LocationSettings {
    Setting base{std::filesystem::path("")};
    Setting cwd{std::filesystem::path("")};
    LocationSettingsMainDirs MainDirs;
    LocationSettingsMaps Maps;
    LocationSettingsTextures Textures;
    LocationSettingsLogging Logging;
    LocationSettingsMods Mods;
    LocationSettingsActors Actors;
    LocationSettingsCards Cards;

    void init(const std::filesystem::path& path) {
        base.set<std::filesystem::path>(SDL_GetBasePath());
        cwd.set<std::filesystem::path>(SDL_GetCurrentDirectory());
        if (!std::filesystem::exists(path)) {
            LOG(LogLevel::Error, "Could not load LocationSettings: file \"%s\" does not exist", path.u8string().c_str());
            return;
        }
        toml::value file;
        try {
            file = toml::parse(path);
        } catch (const toml::syntax_error& err) {
            LOG(LogLevel::Error, "Could not load LocationSettings: error while parsing: %s", err.what());
            return;
        }
        MainDirs.init(file);
        Maps.init(file);
        Textures.init(file);
        Logging.init(file);
        Mods.init(file);
        Actors.init(file);
        Cards.init(file);
    }
};

inline LocationSettings LOCATIONS;


inline std::filesystem::path replace_locations(const std::filesystem::path& input_path) {
    static const std::map<std::string, Setting*> lookup = {
        {"base", &LOCATIONS.base},
        {"cwd", &LOCATIONS.cwd},
        // MainDirs
        {"data_dir", &LOCATIONS.MainDirs.data_dir},
        {"config_dir", &LOCATIONS.MainDirs.config_dir},
        {"resource_dir", &LOCATIONS.MainDirs.resource_dir},
        // Maps
        {"map_dir", &LOCATIONS.Maps.map_dir},
        // Textures
        {"texture_dir", &LOCATIONS.Textures.texture_dir},
        {"texturepack_dir", &LOCATIONS.Textures.texturepack_dir},
        {"missing_texture", &LOCATIONS.Textures.missing_texture},
        {"missing_texture_tile", &LOCATIONS.Textures.missing_texture_tile},
        // Logging
        {"log_dir", &LOCATIONS.Logging.log_dir},
        {"log_file", &LOCATIONS.Logging.log_file},
        {"log_crash_dir", &LOCATIONS.Logging.log_crash_dir},
        // Mods
        {"mod_dir", &LOCATIONS.Mods.mod_dir},
        // Actors
        {"actor_dir", &LOCATIONS.Actors.actor_dir},
        // Cards
        {"deck_dir", &LOCATIONS.Cards.deck_dir},
        {"card_constructor", &LOCATIONS.Cards.card_constructor}
    };

    std::filesystem::path output_path;
    for (const auto& piece : input_path) {
        const std::string piece_str = piece.string();
        if (piece_str.empty())
            continue;

        if (piece_str.front() == '$' && piece_str.back() == '$') {
            const std::string key = piece_str.substr(1, piece_str.size() - 2);
            if (key == "cwd") {
                output_path /= std::filesystem::current_path();
                continue;
            }

            auto itr = lookup.find(key);
            if (itr != lookup.end() && itr->second != nullptr) {
                output_path /= replace_locations(
                    itr->second->get<std::filesystem::path>()
                );
            } else {
                LOG(LogLevel::Warning, "Unknown location variable: %s", key.c_str());
                output_path /= piece;
            }
        } else {
            output_path /= piece;
        }
    }

    return output_path;
}