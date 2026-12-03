#ifndef MAP_HPP
#define MAP_HPP

#include <SDL3/SDL_stdinc.h>
#include <string>
#include <vector>
#include <set>
#include <tuple>
#include <filesystem>
#include <memory>
#include "rapidjson/rapidjson.h"

#include "utils/coordinates.hpp"
#include "utils/iff.hpp"

#include "player.hpp"
#include "actors.hpp"

inline constexpr Uint8 chunk_size = 16;

struct MapTile {
    Uint8 top_index  = 0;
    Uint8 base_index = 0;
    Uint8 height = 0;
    Uint8 surrounding_height = 0xFF;   // Only used by the client
    TileCoords coords{0, 0};
    std::vector<ActorInstance*> actors;
};

struct MapChunk {
    MapTile data[chunk_size][chunk_size];

    /*MapTile* operator()(Uint8 x, Uint8 y) {
        if (x >= chunk_size || y >= chunk_size)
            return nullptr;
        return &data[x][y];
    };*/
};

class Map {
    private:
        std::vector<std::vector<MapChunk>> map_data;

        bool _load_chunk_data_json(rapidjson::Value& chunk_json, const ChunkCoords& coords);
        bool _load_actors_json(rapidjson::Value& actors_json);
        bool _load_chunk_data_iff(IFF_RawChunk* chunk_data, const ChunkCoords& coords);
        bool _load_actors_iff(IFF_FormChunk* actor_list);
        void _allocate();
    public:
        std::vector<std::unique_ptr<Player>> players;
        std::vector<std::string> tile_ids;
        std::vector<std::string> actor_ids;

        std::string name;
        std::filesystem::path path;
        std::string description;
        std::string author;
        std::string creation_date;
        Uint32 version;
        Uint32 rows; // rows of chunks
        Uint32 cols;
        bool iff; // true = iff; false = json

        Uint8 get_surrounding(const TileCoords& coords);
        MapChunk* get_chunk(const ChunkCoords& coords, const bool& suppress_logs=false);
        MapTile* get_tile(const TileCoords& coords, const bool& suppress_logs=false);

        bool load_actors();
        bool load_chunks(const std::vector<ChunkCoords>& chunk_positions);
        bool save(const std::filesystem::path& path);

        // INIT & CLEANUP //
        Map(const std::filesystem::path& map_path);
        ~Map();
};

inline Map* MAIN_MAP;

#endif