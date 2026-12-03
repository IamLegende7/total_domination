#pragma once

#include <SDL3/SDL_stdinc.h>
#include <string>
#include <array>

#include "utils/logger.hpp"

struct UUID4 {
    std::array<Uint8, 16> data;

    UUID4() {
        Uint32 value;
        for (size_t i = 0; i < 16; i += 4) {
            value = SDL_rand_bits();
            data[i + 0] = static_cast<Uint8>(value >> 24);
            data[i + 1] = static_cast<Uint8>(value >> 16);
            data[i + 2] = static_cast<Uint8>(value >> 8);
            data[i + 3] = static_cast<Uint8>(value);
        }
        data[6] = (data[6] & 0x0F) | 0x40;
        data[8] = (data[8] & 0x3F) | 0x80;
    };

    UUID4(const std::string& string) {
        if (string.size() != 36 ||
            string[8] != '-' || string[13] != '-' ||
            string[18] != '-' || string[23] != '-') {
            LOG(LogLevel::Error, "Could not load uuid4 from string \"%s\": Invalid UUID format", string.c_str());
            return;
        }

        auto hex_value = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };

        std::size_t byte_index = 0;
        for (std::size_t i = 0; i < string.size();) {
            if (string[i] == '-') {
                ++i;
                continue;
            }

            if (i + 1 >= string.size() || byte_index >= data.size()) {
                LOG(LogLevel::Error, "Could not load uuid4 from string \"%s\": Invalid UUID format", string.c_str());
                return;
            }

            const int high = hex_value(string[i]);
            const int low  = hex_value(string[i + 1]);
            if (high < 0 || low < 0) {
                LOG(LogLevel::Error, "Could not load uuid4 from string \"%s\": Invalid UUID format", string.c_str());
                return;
            }

            data[byte_index++] = static_cast<Uint8>((high << 4) | low);
            i += 2;
        }

        if (byte_index != data.size()) {
            LOG(LogLevel::Error, "Could not load uuid4 from string \"%s\": Invalid UUID format", string.c_str());
            return;
        }
    }

    std::string str() const {
        char buffer[37];
        std::snprintf(
            buffer,
            sizeof(buffer),
            "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
            data[0],  data[1],  data[2],  data[3],
            data[4],  data[5],
            data[6],  data[7],
            data[8],  data[9],
            data[10], data[11], data[12], data[13], data[14], data[15]
        );
        return std::string(buffer);
    };

    bool operator==(UUID4& b) {
        return (data == b.data);
    };

    bool operator==(const UUID4& b) {
        return (data == b.data);
    };
};