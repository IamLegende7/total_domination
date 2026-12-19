
#include <SDL3/SDL_stdinc.h>
#include <algorithm>
#include <cmath>
#include <limits>

#include "utils/coordinates.hpp"

#include "map.hpp"

static Sint32 to_sint32(float value) {
    return static_cast<Sint32>(std::clamp(
        value,
        static_cast<float>(std::numeric_limits<Sint32>::min()),
        static_cast<float>(std::numeric_limits<Sint32>::max())
    ));
}

static Uint32 to_uint32(float value) {
    return static_cast<Uint32>(std::clamp(
        value,
        0.0f,
        static_cast<float>(std::numeric_limits<Uint32>::max())
    ));
}

/*static Sint32 clamp(Sint32 min, Sint32 value, Sint32 max) {
    return std::max(min, std::min(value, max));
}*/

CanvasCoords WindowCoords::to_canvas_coords(float resolution) const {
    return {
        to_sint32(std::ceil(x*resolution)),
        to_sint32(std::ceil(y*resolution))
    };
}

TileCoords WindowCoords::to_tile_coords() const {
    return {
        to_uint32(std::round(static_cast<float>(texy)*x + static_cast<float>(texx)*y)/(2*texx*texy)),
        to_uint32(std::round(static_cast<float>(texx)*y - static_cast<float>(texy)*x)/(2*texx*texy))
    };
}

MapCoords WindowCoords::to_map_coords() const {
    const TileCoords tile_coords = to_tile_coords();
    return {
        tile_coords.x/chunk_size,
        tile_coords.y/chunk_size,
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
        to_sint32(static_cast<float>(x)+b.x),
        to_sint32(static_cast<float>(y)+b.y)
    };
}

WindowCoords WindowCoords::operator-(WindowCoords b) const {
    return {
        to_sint32(static_cast<float>(x)-b.x),
        to_sint32(static_cast<float>(y)-b.y)
    };
}

bool WindowCoords::operator==(const WindowCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords CanvasCoords::to_window_coords(float resolution) const {
    return {
        to_sint32(std::ceil(x/resolution)),
        to_sint32(std::ceil(y/resolution))
    };
}

TileCoords CanvasCoords::to_tile_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords(resolution);
    return {
        to_uint32(std::round((static_cast<float>(texy)*window_coords.x + static_cast<float>(texx)*window_coords.y)/(2*texx*texy))),
        to_uint32(std::round((static_cast<float>(texx)*window_coords.y - static_cast<float>(texy)*window_coords.x)/(2*texx*texy)))
    };
}

MapCoords CanvasCoords::to_map_coords(float resolution) const {
    const TileCoords tile_coords = to_tile_coords(resolution);
    return {
        tile_coords.x/chunk_size,
        tile_coords.y/chunk_size,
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
        to_sint32(static_cast<float>(x)+b.x),
        to_sint32(static_cast<float>(y)+b.y)
    };
}

CanvasCoords CanvasCoords::operator-(CanvasCoords b) const {
    return {
        to_sint32(static_cast<float>(x)-b.x),
        to_sint32(static_cast<float>(y)-b.y)
    };
}

bool CanvasCoords::operator==(const CanvasCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords TileCoords::to_window_coords() const {
    return {
        to_sint32(std::ceil(static_cast<float>(texx)*(static_cast<float>(x)-y))),
        to_sint32(std::ceil(static_cast<float>(texy)*(static_cast<float>(x)+y)))
    };
}

CanvasCoords TileCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        to_sint32(std::ceil(window_coords.x*resolution)),
        to_sint32(std::ceil(window_coords.y*resolution))
    };
}

MapCoords TileCoords::to_map_coords() const {
    return {
        x/chunk_size,
        y/chunk_size,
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
        to_uint32(static_cast<float>(x)+b.x),
        to_uint32(static_cast<float>(y)+b.y)
    };
}

TileCoords TileCoords::operator-(TileCoords b) const {
    return {
        x > b.x ? x-b.x : 0,
        y > b.y ? y-b.y : 0
    };
}

bool TileCoords::operator==(const TileCoords& b) const {
    return x == b.x && y == b.y;
}



WindowCoords MapCoords::to_window_coords() const {
    TileCoords tile_coords = to_tile_coords();
    return {
        to_sint32(static_cast<float>(texx)*(static_cast<float>(tile_coords.x)-tile_coords.y)),
        to_sint32(static_cast<float>(texy)*(static_cast<float>(tile_coords.x)+tile_coords.y))
    };
}

CanvasCoords MapCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        to_sint32(std::ceil(window_coords.x*resolution)),
        to_sint32(std::ceil(window_coords.y*resolution))
    };
}

TileCoords MapCoords::to_tile_coords() const {
    return {
        to_uint32(static_cast<float>(chunk_x)*chunk_size+tile_x),
        to_uint32(static_cast<float>(chunk_y)*chunk_size+tile_y)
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
        to_uint32(static_cast<float>(chunk_x)+b.chunk_x),
        to_uint32(static_cast<float>(chunk_y)+b.chunk_y),
        to_uint32(static_cast<float>(tile_x)+b.tile_x),
        to_uint32(static_cast<float>(tile_y)+b.tile_y)
    };
}

MapCoords MapCoords::operator-(MapCoords b) const {
    return {
        chunk_x > b.chunk_x ? chunk_x-b.chunk_x : 0,
        chunk_y > b.chunk_y ? chunk_y-b.chunk_y : 0,
        tile_x > b.tile_x ? tile_x-b.tile_x : 0,
        tile_y > b.tile_y ? tile_y-b.tile_y : 0
    };
}

bool MapCoords::operator==(const MapCoords& b) const {
    return chunk_x == b.chunk_x && chunk_y == b.chunk_y
        && tile_x == b.tile_x && tile_y == b.tile_y;
}



WindowCoords ChunkCoords::to_window_coords() const {
    TileCoords tile_coords = to_tile_coords();
    return {
        to_sint32(static_cast<float>(texx)*(static_cast<float>(tile_coords.x)-tile_coords.y)),
        to_sint32(static_cast<float>(texy)*(static_cast<float>(tile_coords.x)+tile_coords.y))
    };
}

CanvasCoords ChunkCoords::to_canvas_coords(float resolution) const {
    WindowCoords window_coords = to_window_coords();
    return {
        to_sint32(std::ceil(window_coords.x*resolution)),
        to_sint32(std::ceil(window_coords.y*resolution))
    };
}

TileCoords ChunkCoords::to_tile_coords() const {
    return {
        to_uint32(static_cast<float>(chunk_x)*chunk_size),
        to_uint32(static_cast<float>(chunk_y)*chunk_size)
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
        to_uint32(static_cast<float>(chunk_x)+b.chunk_x),
        to_uint32(static_cast<float>(chunk_y)+b.chunk_y)
    };
}

ChunkCoords ChunkCoords::operator-(ChunkCoords b) const {
    return {
        chunk_x > b.chunk_x ? chunk_x-b.chunk_x : 0,
        chunk_y > b.chunk_y ? chunk_y-b.chunk_y : 0
    };
}

bool ChunkCoords::operator==(const ChunkCoords& b) const {
    return chunk_x == b.chunk_x && chunk_y == b.chunk_y;
}
