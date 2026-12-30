#pragma once

#include <toml.hpp>
#include <filesystem>
#include <string>
#include <vector>

#include "utils/config.hpp"
#include "utils/logger.hpp"

struct SettingsMapLoading {
    Setting loading_type{0};
    Setting render_distance{-1};

    void init(const toml::value& file) {
        loading_type.load<int>(file, "MapLoading", "loading_type");
        render_distance.load<int>(file, "MapLoading", "render_distance");
    }
};

struct SettingsModServer {
    Setting mods{std::vector<Setting>{}};

    void init(const toml::value& file) {
        mods.load<std::vector<Setting>>(file, "ModServer", "mods");
    }
};

struct SettingsTicking {
    Setting max_frame_rate{720};
    Setting tick_rate{30};
    Setting input_tick_rate{1};
    Setting animation_frame_rate{12};

    void init(const toml::value& file) {
        max_frame_rate.load<int>(file, "Ticking", "max_frame_rate");
        tick_rate.load<int>(file, "Ticking", "tick_rate");
        input_tick_rate.load<int>(file, "Ticking", "input_tick_rate");
        animation_frame_rate.load<int>(file, "Ticking", "animation_frame_rate");
    }
};

struct SettingsMultithreading {
    Setting multithreading{false};
    Setting num_threads{-1};

    void init(const toml::value& file) {
        multithreading.load<bool>(file, "Multithreading", "multithreading");
        num_threads.load<int>(file, "Multithreading", "num_threads");
    }
};

struct SettingsInput {
    Setting input_mode{0};
    Setting camera_speed{7};
    Setting initial_camera_zoom{10};
    Setting camera_bezier_p1{0.42f};
    Setting camera_bezier_p2{0.63f};

    void init(const toml::value& file) {
        input_mode.load<int>(file, "Input", "input_mode");
        camera_speed.load<int>(file, "Input", "camera_speed");
        initial_camera_zoom.load<int>(file, "Input", "initial_camera_zoom");
        camera_bezier_p1.load<float>(file, "Input", "camera_bezier_p1");
        camera_bezier_p2.load<float>(file, "Input", "camera_bezier_p2");
    }
};

struct Settings {
    SettingsMapLoading MapLoading;
    SettingsModServer ModServer;
    SettingsTicking Ticking;
    SettingsMultithreading Multithreading;
    SettingsInput Input;

    void init(const std::filesystem::path& path) {
        if (!std::filesystem::exists(path)) {
            LOG(LogLevel::Error, "Could not load Settings: file \"%s\" does not exist", path.u8string().c_str());
            return;
        }
        toml::value file;
        try {
            file = toml::parse(path);
        } catch (const toml::syntax_error& err) {
            LOG(LogLevel::Error, "Could not load Settings: error while parsing: %s", err.what());
            return;
        }
        MapLoading.init(file);
        ModServer.init(file);
        Ticking.init(file);
        Multithreading.init(file);
        Input.init(file);
    }
};

inline Settings SETTINGS;