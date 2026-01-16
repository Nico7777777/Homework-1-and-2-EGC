//
// Created by nick on 12/14/25.
//

#ifndef GFXFRAMEWORK_TERRAIN_H
#define GFXFRAMEWORK_TERRAIN_H
#include "glm/vec2.hpp"
#include "glm/vec3.hpp"

// ======================== TERRAIN ==========================
enum TerrainType {
    PLAIN,
    STREAM,
    MOUNTAIN
};
struct TerrainTile {
    TerrainType type;
    glm::ivec2 position;
};

// ========================== RAILS ===========================
enum RailType {
    RAIL_PLAIN,
    RAIL_BRIDGE,
    RAIL_TUNNEL
};
enum RailState {
    RAIL_GOOD,
    RAIL_DAMAGED,
};
constexpr glm::ivec2 dirs[] = {{0, 1}, {0, -1}, {-1, 0}, {1, 0}};

using namespace glm;
class Rail {
public:
    ivec2 gridPos{};   // (x,y) coords
    vec2 worldPos{};   // position in world
    RailType type = RAIL_PLAIN;
    RailState state = RAIL_GOOD;
    float damageTimer;        // timp de când e avariat
    float deformPhase;        // pt wobble
    float rotation{0}; // vertical_orientation => true: vertical; false: horizontal;
    int dir;


    Rail(ivec2 gP, vec2 wP);
    Rail(ivec2 gP, vec2 wP, RailType t);
    Rail(ivec2 gP, vec2 wP, RailType t, RailState s);
    static RailType getRailType(TerrainType terrain);
};
#endif //GFXFRAMEWORK_TERRAIN_H