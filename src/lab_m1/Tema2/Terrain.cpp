// //
// // Created by nick on 12/14/25.
// //
//
// #include "Terrain.h"
// Rail::Rail(const ivec2 gP, const vec2 wP) : dir(0) {
//     gridPos = gP;
//     worldPos = wP;
//     type = RAIL_PLAIN;
//     state = RAIL_GOOD;
//     damageTimer = 0.f;
//     deformPhase = 0.f;
// }
//
// Rail::Rail(const ivec2 gP, const vec2 wP, const RailType t) : dir(0) {
//     gridPos = gP;
//     worldPos = wP;
//     type = t;
//     state = RAIL_GOOD;
//     damageTimer = 0.f;
//     deformPhase = 0.f;
// }
//
// Rail::Rail(const ivec2 gP, const vec2 wP,
//            const RailType t, const RailState s) : dir(0) {
//     gridPos = gP;
//     worldPos = wP;
//     type = t;
//     state = s;
//     damageTimer = 0.f;
//     deformPhase = 0.f;
// }
//
// RailType Rail::getRailType(const TerrainType terrain){
//     switch (terrain) {
//         case PLAIN:  return RAIL_PLAIN;
//         case STREAM: return RAIL_BRIDGE;
//         default:     return RAIL_TUNNEL;
//     }
// }
