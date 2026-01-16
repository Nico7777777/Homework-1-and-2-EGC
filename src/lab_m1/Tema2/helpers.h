#pragma once
#include "Terrain.h"
#include "glm/ext/scalar_constants.hpp"
#include "glm/gtc/constants.hpp"
#include "lab_m1/Tema1/Boilerplate.h"

enum ResourceType {
    WOOD,
    GRAINS,
    ROCK
};
using namespace glm;
static float ShortestAngleDiff(CF src, CF target) {
    constexpr auto TWO_PI = two_pi<float>();
    float diff = target - src;
    while (diff <= -pi<float>()) diff += TWO_PI;
    while (diff >  pi<float>()) diff -= TWO_PI;
    return diff;
}

// helper: interpolare liniară pe cel mai scurt drum (în radiani)
static float LerpAngle(CF from, CF to, CF t) {
    CF diff = ShortestAngleDiff(from, to);
    return from + diff * t;
}
int getNeighs(vector<vector<bool>> railGrid, TerrainTile tile, CI length, CI width);
Mesh* CreateCylinderMesh(S_ name, CF radius, CF length, CI segments, CV3 &color);
