#include "forest_components.h"
#include <random>

std::random_device Forest::rDev{};
mt19937 Forest::gen{ rDev() };
uniform_int_distribution<> Forest::int_dis{1, 100};
uniform_real_distribution<> Forest::frac_dis{1.0, 4.0};

int Forest::treeTileSize = 5;
int Forest::treesPerRow = 15;
pair<int, int> Forest::startingPointTrees = pair{-15, -15};

pair<float, float> Forest::getTreePos (const pair<int, int> &tilePos) {
    return {
        tilePos.first + frac_dis(gen),
        tilePos.second + frac_dis(gen)
    };
}