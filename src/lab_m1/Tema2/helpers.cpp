#include <vector>

#include "Terrain.h"
#include "core/gpu/mesh.h"
#include "lab_m1/Tema1/Boilerplate.h"

using namespace std;
int getNeighs(vector<vector<bool>> railGrid, const TerrainTile tile, CI length, CI width) {
    int neighs = 0;
    CI x = tile.position.x;
    CI y = tile.position.y;
    if (x > 0 and railGrid[x-1][y]) neighs++;
    if (x < length and railGrid[x+1][y]) neighs++;
    if (y > 0 and railGrid[x][y-1]) neighs++;
    if (y < width and railGrid[x][y+1]) neighs++;
    return neighs;
}
Mesh* CreateCylinderMesh(S_ name, CF radius, CF length, CI segments, CV3 &color) {
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    const float half = length * 0.5f;
    for (int i = 0; i < segments; ++i) {
        CF a = 2.0f * glm::pi<float>() * i / segments;
        CF x = cos(a) * radius;
        CF y = sin(a) * radius;
        // In spate
        vertices.emplace_back(vec3(x, y, -half), color);
        // In Fata
        vertices.emplace_back(vec3(x, y, +half), color);
    }

    // Creăm fețele laterale (quads = 2 tri)
    for (int i = 0; i < segments; ++i) {
        CI i0 = 2 * i;
        CI i1 = 2 * ((i + 1) % segments);
        CI i0f = i0 + 1;
        CI i1f = i1 + 1;

        // tri 1: i0, i1, i0f
        indices.push_back(i0);
        indices.push_back(i1);
        indices.push_back(i0f);

        // tri 2: i1, i1f, i0f
        indices.push_back(i1);
        indices.push_back(i1f);
        indices.push_back(i0f);
    }

    CI centerBack = vertices.size();
    vertices.emplace_back(glm::vec3(0.0f, 0.0f, -half), color);
    for (int i = 0; i < segments; ++i) {
        CI a = 2 * i;
        CI b = 2 * ((i + 1) % segments);
        indices.push_back(centerBack);
        indices.push_back(b);
        indices.push_back(a);
    }
    // center front
    CI centerFront = vertices.size();
    vertices.emplace_back(vec3(0.0f, 0.0f, +half), color);
    for (int i = 0; i < segments; ++i) {
        CI a = 2 * i + 1;
        CI b = 2 * ((i + 1) % segments) + 1;
        // notăm ordinea inversă pentru a păstra normalele orientate corect
        indices.push_back(centerFront);
        indices.push_back(a);
        indices.push_back(b);
    }

    const auto m = new Mesh(name);
    m->InitFromData(vertices, indices);
    return m;
}

// În Init(), după ce ai creat "box" și "sphere", adaugă:
// meshes["rail_cylinder"] = CreateCylinderMesh("rail_cylinder", 0.06f * squareTileSize, 0.9f * squareTileSize, 20, vec3(0.2f));