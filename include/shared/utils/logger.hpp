#pragma once

#include <SDL3/SDL.h>
#include <string>
#include <filesystem>
#include <sstream>
#include <fstream>
#include <cstdarg>
#include <cstdio>

static std::filesystem::path log_file = "none";
static std::ofstream log_stream;
inline bool set_logfile(const std::filesystem::path& file) {
    if (!std::filesystem::exists(file))
        return false;
    log_file = file;
    log_stream.open(file, std::ios::out | std::ios::trunc);
    if (!log_stream.is_open())
        return false;
    log_stream << "<< Cleared log file >>" << std::endl;
    return true;
};

inline void close() {
    if (log_stream.is_open())
        log_stream.close();
};


// Windows is stupid
enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error,
    Critical
};

constexpr const char* level_string[] = {
    "Debug    ",
    "Info     ",
    "Warning  ",
    "ERROR    ",
    "CRITICAL "
};
constexpr int level_string_size = sizeof(level_string) / sizeof(level_string[0]);

constexpr const char* colour_code[] = {
    "\033[32m",   // Green
    "\033[37m",   // White
    "\033[33m",   // Yellow
    "\033[31m",   // Red
    "\033[41;37m" // Red background with white text
};
constexpr int colour_code_size = sizeof(colour_code) / sizeof(colour_code[0]);

inline void internal_log(int log_level, const std::string& message) {
    if (log_level >= level_string_size || log_level >= colour_code_size)
        return;
    SDL_Log("%s", (std::string(colour_code[log_level])+std::string(level_string[log_level])+"\033[0m "+message).c_str());
    if (log_stream.is_open())
        log_stream << std::string(level_string[log_level])+" "+message << std::endl;  
};

inline void cpp_log(const std::filesystem::path& file, const std::string& /*func*/, int line, LogLevel log_level, const char* format, ...) {
    std::ostringstream oss;
        va_list args;
        va_start(args, format);
        char buffer[256];
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
    oss << buffer;
    const std::string message = oss.str();
    internal_log(static_cast<int>(log_level), std::string("[")+file.filename().u8string()+":"+std::to_string(line)+"] "+message);
}

#define LOG(level, format, ...) cpp_log(__FILE__, __func__, __LINE__, level, format, ##__VA_ARGS__)