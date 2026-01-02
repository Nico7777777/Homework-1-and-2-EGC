//
// Created by nick on 12/14/25.
//

#include "SgDraw.h"

#include "Terrain.h"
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

void sgDraw::drawLocomotive(MeshMap &meshes, Tema2& t) {
    // constexpr auto ORIGIN = vec3(0, 0, 0);
    // const auto a = object2D::CreateSquare("cabinGreen", ORIGIN, t.squareSide, GREEN, true);
    // const auto b = ob2D::CreateRectangle("yellow_platform", ORIGIN,
    //                                      YELLOW, t.platformWidth, t.platformHeight, true);
    // const auto c = ob2D::CreateRectangle("bodyBlue", ORIGIN,
    //                                      BLUE, t.bodyBlueWidth, t.bodyBlueHeight, true);
    // const auto d = ob2D::CreateCircle("wheelRed", ORIGIN, t.wheelDiameter, RED, true);
    // const auto e = ob2D::CreateRectangle("pinkDot", ORIGIN, PINK, t.pinkDotSide, t.pinkDotSide, true);
    //
    // meshes["cabinGreen"] = a;       t.AddMeshToList(a);
    // meshes["yellow_platform"] = b;  AddMeshToList(b);
    // meshes["bodyBlue"] = c;         AddMeshToList(c);
    // meshes["wheelRed"] = d;         AddMeshToList(d);
    // meshes["pinkDot"] = e;          AddMeshToList(e);
}
