#pragma once

#include <toml.hpp>
#include <filesystem>
#include <string>

#include "utils/config.hpp"
#include "utils/logger.hpp"

#include "settings/locations.hpp"

struct RenderSettingsMisc {
    Setting render_mode{1};
    Setting gpu_driver{std::string("vulkan")};
    Setting texture_atlas_size{0};
    Setting vsync{true};
    Setting resolution{2};
    Setting font{std::filesystem::path("$resource_dir$/fonts/RobotoMono-Regular.ttf")};
    Setting font_size{25.0f};

    void init(const toml::value& file) {
        render_mode.load<int>(file, "Misc", "render_mode");
        gpu_driver.load<std::string>(file, "Misc", "gpu_driver");
        texture_atlas_size.load<int>(file, "Misc", "texture_atlas_size");
        vsync.load<bool>(file, "Misc", "vsync");
        resolution.load<int>(file, "Misc", "resolution");
        font.load<std::filesystem::path>(file, "Misc", "font");
        font_size.load<float>(file, "Misc", "font_size");

        font.set(replace_locations(font.get<std::filesystem::path>()));
    }
};

struct RenderSettingsShaders {
    Setting shader{std::filesystem::path("none")};
    Setting online_shaders{true};

    void init(const toml::value& file) {
        shader.load<std::filesystem::path>(file, "Shaders", "shader");
        online_shaders.load<bool>(file, "Shaders", "online_shaders");
    }
};

struct RenderSettings {
    RenderSettingsMisc Misc;
    RenderSettingsShaders Shaders;

    void init(const std::filesystem::path& path) {
        if (!std::filesystem::exists(path)) {
            LOG(LogLevel::Error, "Could not load RenderSettings: file \"%s\" does not exist", path.u8string().c_str());
            return;
        }
        toml::value file;
        try {
            file = toml::parse(path);
        } catch (const toml::syntax_error& err) {
            LOG(LogLevel::Error, "Could not load RenderSettings: error while parsing: %s", err.what());
            return;
        }
        Misc.init(file);
        Shaders.init(file);
    }
};

inline RenderSettings RENDER_SETTINGS;