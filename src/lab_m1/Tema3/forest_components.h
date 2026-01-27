#pragma once
#ifndef GFXFRAMEWORK_FOREST_COMPONENTS_H
#define GFXFRAMEWORK_FOREST_COMPONENTS_H
#include <random>

#include "glm/vec3.hpp"
#endif //GFXFRAMEWORK_FOREST_COMPONENTS_H


using namespace std;
struct Firefly {
    glm::vec3 center;
    float radius;
    float omega;
    float phase;

    float verticalAmp;
    float verticalOmega;
    float verticalPhase;
};

struct SpotLight {
    glm::vec3 Direction{}, Position{};
    glm::vec3 Color{};
    float OuterCutOff, CutOff;
    SpotLight() {
        Position = glm::vec3(0.0f);
        Direction = glm::vec3(0.0f, -1.0f, 0.0f);
        Color = glm::vec3(1.0f, 1.0f, 1.0f);
        CutOff = 0;//glm::cos(glm::radians(12.5f));      // Unghi interior
        OuterCutOff = 0;//glm::cos(glm::radians(17.5f)); // Unghi exterior
    }
};

class Forest {
public:
    static uniform_real_distribution<> frac_dis;
    static uniform_int_distribution<> int_dis;
    static random_device rDev;
    static mt19937 gen;
    static int treeTileSize, treesPerRow;
    static pair<int, int> startingPointTrees;

    static pair<float, float> getTreePos (const pair<int, int> &tilePos);
};