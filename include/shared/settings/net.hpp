#ifndef SETTINGS_NET_HPP
#define SETTINGS_NET_HPP

#include <string>

#include "utils/config.hpp"

inline std::map<std::string, Setting> NETWORK_SETTINGS;

inline void init_main_settings(const std::filesystem::path& config_file) {
    // Connection //
    NETWORK_SETTINGS["server_ip"] = Setting(load_setting<std::string>(config_file, "Connection", "server_ip", "td.arloth.net"));
    NETWORK_SETTINGS["port"] = Setting(load_setting<int>(config_file, "Connection", "port", 25500));
    // Server //
    NETWORK_SETTINGS["require_authentication"] = Setting(load_setting<bool>(config_file, "Server", "require_authentication", true));
}

#endif