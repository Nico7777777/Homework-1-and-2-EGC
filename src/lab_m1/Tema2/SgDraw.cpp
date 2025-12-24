//
// Created by nick on 12/14/25.
//

#include "SgDraw.h"

#include "Terrain.h"
#include "lab_m1/lab3/transform2D.h"
using namespace m1;

sgDraw& sgDraw::GetInstance() {
    static sgDraw instance;
    return instance;
}
Mesh* sgDraw::drawTerrain(MeshMap& meshes, const TerrainTile tile) {
    Mesh* mesh = nullptr;

    switch (tile.type) {
        case PLAIN:
            mesh = meshes["terrain_plain"];
            break;
        case STREAM:
            mesh = meshes["terrain_water"];
            break;
        case MOUNTAIN:
            mesh = meshes["terrain_mountain"];
            break;
        default: return nullptr;
    }
    return mesh;
}