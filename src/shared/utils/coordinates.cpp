#include <SDL3/SDL_stdinc.h>
#include <cmath>

#include "utils/coordinates.hpp"

#include "map.hpp"

// TODO: Casting (fixing narrowing conversions)

static Sint32 clamp(Sint32 min, Sint32 value) {
    return std::max(min, value);
}

static Sint32 clamp(Sint32 min, Sint32 value, Sint32 max) {
    return std::max(min, std::min(value, max));
}

CanvasCoords WindowCoords::to_canvas_coords(float resolution) const {
    return {
        static_cast<Sint32>(std::ceil(x*resolution)),
        static_cast<Sint32>(std::ceil(y*resolution))
    };
}

TileCoords WindowCoords::to_tile_coords() const {
    return {
        static_cast<Uint32>(clamp(0, std::round((texy*x + texx*y)/(2*texx*texy)))),
        static_cast<Uint32>(clamp(0, std::round((texx*y - texy*x)/(2*texx*texy))))
    };
}

MapCoords WindowCoords::to_map_coords() const {
    const TileCoords tile_coords = to_tile_coords();
    return {
        static_cast<Uint32>(clamp(0, std::floor(tile_coords.x/chunk_size))),
        static_cast<Uint32>(clamp(0, std::floor(tile_coords.y/chunk_size))),
        tile_coords.x%chunk_size,
        tile_coords.y%chunk_size
    };
}

ChunkCoords WindowCoords::to_chunk_coords() const {
    const MapCoords map_coords = to_map_coords();
    return {
        map_coords.chunk_x,
        map_coords.chunk_y
    };
}

WindowCoords WindowCoords::operator+(WindowCoords b) const {
    return {
        x+b.x,
        y+b.y
    };
}

WindowCoords WindowCoords::operator-(WindowCoords b) const {
    return {
        x-b.x,
        y-b.y
    };
}

bool WindowCoords::operator==(const WindowCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords CanvasCoords::to_window_coords(float resolution) const {
    return {
        std::ceil(x/resolution),
        std::ceil(y/resolution)
    };
}

TileCoords CanvasCoords::to_tile_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords(resolution);
    return {
        clamp(0, std::round((texy*window_coords.x + texx*window_coords.y)/(2*texx*texy))),
        clamp(0, std::round((texx*window_coords.y - texy*window_coords.x)/(2*texx*texy)))
    };
}

MapCoords CanvasCoords::to_map_coords(float resolution) const {
    const TileCoords tile_coords = to_tile_coords(resolution);
    return {
        clamp(0, std::floor(tile_coords.x/chunk_size)),
        clamp(0, std::floor(tile_coords.y/chunk_size)),
        tile_coords.x%chunk_size,
        tile_coords.y%chunk_size
    };
}

ChunkCoords CanvasCoords::to_chunk_coords(float resolution) const {
    const MapCoords map_coords = to_map_coords(resolution);
    return {
        map_coords.chunk_x,
        map_coords.chunk_y
    };
}

CanvasCoords CanvasCoords::operator+(CanvasCoords b) const {
    return {
        x+b.x,
        y+b.y
    };
}

CanvasCoords CanvasCoords::operator-(CanvasCoords b) const {
    return {
        x-b.x,
        y-b.y
    };
}

bool CanvasCoords::operator==(const CanvasCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords TileCoords::to_window_coords() const {
    return {
        texx*(x-y),
        texy*(x+y)
    };
}

CanvasCoords TileCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        std::ceil(window_coords.x*resolution),
        std::ceil(window_coords.y*resolution)
    };
}

MapCoords TileCoords::to_map_coords() const {
    return {
        std::floor(x/chunk_size),
        std::floor(y/chunk_size),
        x%chunk_size,
        y%chunk_size
    };
}

ChunkCoords TileCoords::to_chunk_coords() const {
    const MapCoords map_coords = to_map_coords();
    return {
        map_coords.chunk_x,
        map_coords.chunk_y
    };
}

TileCoords TileCoords::operator+(TileCoords b) const {
    return {
        x+b.x,
        y+b.y
    };
}

TileCoords TileCoords::operator-(TileCoords b) const {
    return {
        clamp(0, x-b.x),
        clamp(0, y-b.y)
    };
}

bool TileCoords::operator==(const TileCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords MapCoords::to_window_coords() const {
    TileCoords tile_coords = to_tile_coords();
    return {
        texx*(tile_coords.x-tile_coords.y),
        texy*(tile_coords.x+tile_coords.y)
    };
}

CanvasCoords MapCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        std::ceil(window_coords.x*resolution),
        std::ceil(window_coords.y*resolution)
    };
}

TileCoords MapCoords::to_tile_coords() const {
    return {
        (chunk_x*chunk_size)+tile_x,
        (chunk_y*chunk_size)+tile_y
    };
}

ChunkCoords MapCoords::to_chunk_coords() const {
    return {
        chunk_x,
        chunk_y
    };
}

MapCoords MapCoords::operator+(MapCoords b) const {
    return {
        chunk_x+b.chunk_x,
        chunk_y+b.chunk_y,
        tile_x+b.tile_x,
        tile_y+b.tile_y
    };
}

MapCoords MapCoords::operator-(MapCoords b) const {
    return {
        clamp(0, chunk_x-b.chunk_x),
        clamp(0, chunk_y-b.chunk_y),
        clamp(0, tile_x-b.tile_x),
        clamp(0, tile_y-b.tile_y)
    };
}

bool MapCoords::operator==(const MapCoords& b) const {
    return chunk_x == b.chunk_x && chunk_y == b.chunk_y
        && tile_x == b.tile_x && tile_y == b.tile_y;
}



WindowCoords ChunkCoords::to_window_coords() const {
    TileCoords tile_coords = to_tile_coords();
    return {
        texx*(tile_coords.x-tile_coords.y),
        texy*(tile_coords.x+tile_coords.y)
    };
}

CanvasCoords ChunkCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        std::ceil(window_coords.x*resolution),
        std::ceil(window_coords.y*resolution)
    };
}

TileCoords ChunkCoords::to_tile_coords() const {
    return {
        (chunk_x*chunk_size),
        (chunk_y*chunk_size)
    };
}

MapCoords ChunkCoords::to_map_coords() const {
    return {
        chunk_x,
        chunk_y,
        0,
        0
    };
}

ChunkCoords ChunkCoords::operator+(ChunkCoords b) const {
    return {
        chunk_x+b.chunk_x,
        chunk_y+b.chunk_y
    };
}

ChunkCoords ChunkCoords::operator-(ChunkCoords b) const {
    return {
        clamp(0, chunk_x-b.chunk_x),
        clamp(0, chunk_y-b.chunk_y)
    };
}

bool ChunkCoords::operator==(const ChunkCoords& b) const {
    return chunk_x == b.chunk_x && chunk_y == b.chunk_y;
}