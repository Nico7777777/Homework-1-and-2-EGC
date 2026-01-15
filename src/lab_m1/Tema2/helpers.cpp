#include <vector>

#include "Terrain.h"

using namespace std;
int getNeighs(vector<vector<bool>> railGrid, const TerrainTile tile, int length, int width) {
    int neighs = 0;
    int x = tile.position.x;
    int y = tile.position.y;
    if (x > 0 and railGrid[x-1][y]) neighs++;
    if (x < length and railGrid[x+1][y]) neighs++;
    if (y > 0 and railGrid[x][y-1]) neighs++;
    if (y < width and railGrid[x][y+1]) neighs++;
    return neighs;
}