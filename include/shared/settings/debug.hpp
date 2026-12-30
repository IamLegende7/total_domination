#pragma once

#include <toml.hpp>
#include <filesystem>

#include "utils/config.hpp"
#include "utils/logger.hpp"

struct DebugSettingsRenderring {
    Setting show_tile_hiding{false};
    Setting save_texture_atlases{false};

    void init(const toml::value& file) {
        show_tile_hiding.load<bool>(file, "Renderring", "show_tile_hiding");
        save_texture_atlases.load<bool>(file, "Renderring", "save_texture_atlases");
    }
};

struct DebugSettingsHUD {
    Setting show_coords{false};
    Setting show_fps{false};
    Setting show_tps{false};

    void init(const toml::value& file) {
        show_coords.load<bool>(file, "HUD", "show_coords");
        show_fps.load<bool>(file, "HUD", "show_fps");
        show_tps.load<bool>(file, "HUD", "show_tps");
    }
};

struct DebugSettingsOverwritingUI {
    Setting force_load_map{std::filesystem::path("none")};

    void init(const toml::value& file) {
        force_load_map.load<std::filesystem::path>(file, "OverwritingUI", "force_load_map");
    }
};

struct DebugSettingsTests {
    Setting test_logger{false};
    Setting test_mod_server{false};
    Setting test_iff{false};

    void init(const toml::value& file) {
        test_logger.load<bool>(file, "Tests", "test_logger");
        test_mod_server.load<bool>(file, "Tests", "test_mod_server");
        test_iff.load<bool>(file, "Tests", "test_iff");
    }
};

struct DebugSettings {
    DebugSettingsRenderring Renderring;
    DebugSettingsHUD HUD;
    DebugSettingsOverwritingUI OverwritingUI;
    DebugSettingsTests Tests;

    void init(const std::filesystem::path& path) {
        if (!std::filesystem::exists(path)) {
            LOG(LogLevel::Error, "Could not load DebugSettings: file \"%s\" does not exist", path.u8string().c_str());
            return;
        }
        toml::value file;
        try {
            file = toml::parse(path);
        } catch (const toml::syntax_error& err) {
            LOG(LogLevel::Error, "Could not load DebugSettings: error while parsing: %s", err.what());
            return;
        }
        Renderring.init(file);
        HUD.init(file);
        OverwritingUI.init(file);
        Tests.init(file);
    }
};

inline DebugSettings DEBUG;