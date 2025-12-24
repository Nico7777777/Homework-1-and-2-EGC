//
// Created by nick on 12/14/25.
//

#ifndef GFXFRAMEWORK_SGDRAW_H
#define GFXFRAMEWORK_SGDRAW_H
#include "Terrain.h"

#endif //GFXFRAMEWORK_SGDRAW_H
#pragma once

#include "lab_m1/Tema1/Boilerplate.h"

using MeshMap = std::unordered_map<std::string, Mesh*>;

namespace m1 {

    class sgDraw final {
    public:
        sgDraw(const sgDraw&) = delete;
        sgDraw& operator=(const sgDraw&) = delete;
        static sgDraw& GetInstance();
        static Mesh* drawTerrain(MeshMap& meshes, TerrainTile tile);

    private:
        sgDraw() = default;
        ~sgDraw() = default;
    };
}