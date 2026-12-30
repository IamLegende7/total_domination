#pragma once

#include <toml.hpp>
#include <string>

#include "utils/config.hpp"
#include "utils/logger.hpp"

struct NetworkSettingsConnection {
    Setting server_ip{std::string("localhost")};
    Setting port{25500};

    void init(const toml::value& file) {
        server_ip.load<std::string>(file, "Connection", "server_ip");
        port.load<int>(file, "Connection", "port");
    }
};

struct NetworkSettings {
    NetworkSettingsConnection Connection;

    void init(const std::filesystem::path& path) {
        if (!std::filesystem::exists(path)) {
            LOG(LogLevel::Error, "Could not load NetworkSettings: file \"%s\" does not exist", path.u8string().c_str());
            return;
        }
        toml::value file;
        try {
            file = toml::parse(path);
        } catch (const toml::syntax_error& err) {
            LOG(LogLevel::Error, "Could not load NetworkSettings: error while parsing: %s", err.what());
            return;
        }
        Connection.init(file);
    }
};

inline NetworkSettings NETWORK_SETTINGS;