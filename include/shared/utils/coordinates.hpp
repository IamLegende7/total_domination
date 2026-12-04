#pragma once

#include <SDL3/SDL_stdinc.h>

inline constexpr Uint8 texx = 16;
inline constexpr Uint8 texy = 11;

struct CanvasCoords;
struct TileCoords;
struct MapCoords;
struct ChunkCoords;

// TODO: implement operator-()

struct WindowCoords {
    /* 
        Coordinates in the Window in Pixels.
        Relative to the upper left corner of the Window.
    */
    Sint32 x = 0;
    Sint32 y = 0;

    CanvasCoords to_canvas_coords(float resolution = 1.0f) const;
    TileCoords to_tile_coords() const;
    MapCoords to_map_coords() const;
    ChunkCoords to_chunk_coords() const;

    WindowCoords operator+(WindowCoords b) const;
    WindowCoords operator-(WindowCoords b) const;

    bool operator==(const WindowCoords& b) const;
};

struct CanvasCoords {
    /* 
        Coordinates on a Texture in Pixels.
        Relative to the upper left corner of the Texture.
    */
    Sint32 x = 0;
    Sint32 y = 0;

    WindowCoords to_window_coords(float resolution = 1.0f) const;
    TileCoords to_tile_coords(float resolution = 1.0f) const;
    MapCoords to_map_coords(float resolution = 1.0f) const;
    ChunkCoords to_chunk_coords(float resolution = 1.0f) const;

    CanvasCoords operator+(CanvasCoords b) const;
    CanvasCoords operator-(CanvasCoords b) const;

    bool operator==(const CanvasCoords& b) const;
};

struct TileCoords {
    /*
        The coordinates of a tile in a Map. 
        Takes in to account all other tiles, does not seperate chunk and tile coordinates.
        Relative to the top most tile.
    */
    Uint32 x = 0;
    Uint32 y = 0;

    WindowCoords to_window_coords() const;
    CanvasCoords to_canvas_coords(float resolution = 1.0f) const;
    MapCoords to_map_coords() const;
    ChunkCoords to_chunk_coords() const;

    TileCoords operator+(TileCoords b) const;
    TileCoords operator-(TileCoords b) const;

    bool operator==(const TileCoords& b) const;
};

struct MapCoords {
    /*
        The coordinates of a tile in a Map. 
        Seperates chunk and tile coordinates.
        Relative to the top most chunk & top most tile in that chunk.
    */
    Uint32 chunk_x = 0;
    Uint32 chunk_y = 0;
    Uint32 tile_x  = 0;
    Uint32 tile_y  = 0;

    WindowCoords to_window_coords() const;
    CanvasCoords to_canvas_coords(float resolution = 1.0f) const;
    TileCoords to_tile_coords() const;
    ChunkCoords to_chunk_coords() const;

    MapCoords operator+(MapCoords b) const;
    MapCoords operator-(MapCoords b) const;

    bool operator==(const MapCoords& b) const;
};

struct ChunkCoords { // TODO: finish implementing ChunkCoords
    /*
        The coordinates of a chunk in a Map. 
        Like MapCoords but only with the chunk coords.
    */
    Uint32 chunk_x = 0;
    Uint32 chunk_y = 0;

    WindowCoords to_window_coords() const;
    CanvasCoords to_canvas_coords(float resolution = 1.0f) const;
    TileCoords to_tile_coords() const;
    MapCoords to_map_coords() const;

    ChunkCoords operator+(ChunkCoords b) const;
    ChunkCoords operator-(ChunkCoords b) const;

    bool operator==(const ChunkCoords& b) const;
};