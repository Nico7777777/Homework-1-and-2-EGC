//
// Created by nick on 12/13/25.
//
#include <iostream>
#include <ranges>
#include <random>

#include "components/text_renderer.h"
#include "utils.h"
#include "Tema2.h"

#include "helpers.h"
#include "SgDraw.h"
#include "lab_m1/lab3/object2D.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "lab_m1/Tema1/ob2D.h"
#include "lab_m1/Tema1/transform2D.h"
#define CA const auto;

using namespace std;
using namespace m1;

Tema2::Tema2() :
trainRotationAngle(0), movementSpeed(0), rotationSpeed(0),
translateX(0), translateY(0), scaleX(1), scaleY(1), angularStep(0),
mapWidth(43), mapHeight(24), gen(std::random_device{}() + 13) {
    // ================================ general movement =====================
    trainPosition = vec3(200, 150, 0);
    trainX = f_to_i((trainPosition.x + tileSize) / i_to_f(mapWidth)) + 2;
    trainY = f_to_i((trainPosition.y - tileSize) / i_to_f(mapHeight));
    // cout << "trainX: " << trainX << " trainY: " << trainY << '\n';
    modelMatrix = mat3(0);
    window = Engine::GetWindow();

    // ============================= train composition ==========================
    squareSide = 30;
    platformWidth = 94.5, platformHeight = 6;
    wheelDiameter = 6;
    bodyBlueHeight = 15; bodyBlueWidth = 60;

    corner = vec3(130, 200, 0);
    yellow_platform_offset = vec3(0, platformHeight, 0);
    bodyBlue_offset = vec3(squareSide, 0, 0);
    wheel_offset = vec3(-wheelDiameter, wheelDiameter+platformHeight, 0);
    dis = uniform_int_distribution<>(0, INT_MAX);

}
void drawVagon() {

}
Tema2::~Tema2() = default;
void Tema2::Init() {
    resolution = window->GetResolution();
    const auto camera = GetSceneCamera();
    camera->SetOrthographic(0,
        i_to_f(resolution.x), 0,
        i_to_f(resolution.y), 0.01f, 400);
    constexpr auto ORIGIN = vec3(0, 0, 0);
    camera->SetPosition(vec3(0, 0, 50));
    camera->SetRotation(ORIGIN);
    cout << "bla bla\n";
    camera->Update();
    GetCameraInput()->SetActive(false);

    AddMeshToList( // ================= PLAIN terrain =====================
        ob2D::CreateRectangle( "terrain_plain", ORIGIN,
            PLAIN_GREEN, tileSize, tileSize, true)
    );
    AddMeshToList( // ================ WATER terrain ======================
        ob2D::CreateRectangle( "terrain_water", ORIGIN,
            WATER_BLUE, tileSize, tileSize, true)
    );
    AddMeshToList( // ================= MOUNTAIN terrain ==================
        ob2D::CreateRectangle( "terrain_mountain", ORIGIN,
            MOUNTAIN_BROWN, tileSize, tileSize, true)
    );


    // Initialize angularStep
    angularStep = 0;
    drawLocomotive();
    // drawLocomotive();
    GenerateTerrain();

    railMask.resize(mapHeight,
    std::vector<bool>(mapWidth, false));

    GenerateRandomRailPath(trainX, trainY);

    // ================= RAILS =================

    // regular rail (PLAIN)
    AddMeshToList( // regular one -> STRAIGHT shaped
        ob2D::CreateRectangle("rail_plain", ORIGIN,
                    REGULAR_RAIL, tileSize, 12, true)
    );
    AddMeshToList( // corner case -> L shaped
        ob2D::CreateRectangle("rail_corner", ORIGIN,
            REGULAR_RAIL, tileSize, 12, true)
    );
    // pod (linie)
    AddMeshToList(
        ob2D::CreateRectangle("rail_bridge", ORIGIN,
                    WATER_RAIL1, tileSize, 4, true)
    );

    // tunel corp
    AddMeshToList(
        ob2D::CreateRectangle("rail_tunnel_body", ORIGIN,
                    WATER_RAIL2, tileSize, 14, true)
    );

    // tunel gol
    AddMeshToList(
        ob2D::CreateRectangle("rail_tunnel_hole", ORIGIN,
                    MOUNTAIN_RAIL, 20, true)
    );
}

void Tema2::drawLocomotive() {
    constexpr auto ORIGIN = vec3(0, 0, 0);
    const auto a = ob2D::CreateSquare("cabinGreen", ORIGIN, GREEN, squareSide, true);
    const auto b = ob2D::CreateRectangle("yellow_platform", ORIGIN,
                        YELLOW, platformWidth, platformHeight, true);
    const auto c = ob2D::CreateRectangle("bodyBlue", ORIGIN,
                        BLUE, bodyBlueWidth, bodyBlueHeight, true);
    const auto d = ob2D::CreateCircle("wheelRed", ORIGIN, wheelDiameter, RED, true);
    AddMeshToList(a);
    AddMeshToList(b);
    AddMeshToList(c);
    AddMeshToList(d);
    meshes["cabinGreen"] = a;
    meshes["yellow_platform"] = b;
    meshes["bodyBlue"] = c;
    meshes["wheelRed"] = d;

}
void Tema2::drawVagon() {
}

void Tema2::FrameStart()
{
    glClearColor(0, 0, 0, 1);  // fundal negru
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(0, 0, resolution.x, resolution.y);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
}

void Tema2::Update(CF deltaTimeSeconds)
{
    static float damageAccum = 0;
    damageAccum += deltaTimeSeconds;


    // =========================================================
    // ==                    DAMAGE CHECKING                  ==
    // =========================================================
    if (damageAccum > 1.0f) { // 1 check/sec
        damageAccum = 0;

        // enhanced-for using enumeration over standard library templated vector
        for (auto [idx, rail] : rails | std::views::enumerate ) {
            // cout << idx << " -> " << rail.gridPos.x << ", " << rail.gridPos.y << endl;
            if (rail.state == RAIL_GOOD) {
                if (constexpr float p = 0.07f; i_to_f(dis(gen) / RAND_MAX) < p) {
                    rail.state = RAIL_DAMAGED;
                    rail.damageTimer = 0;
                }
            }
            // else continue, if already damaged
        }
        // cout << "============================\n";
    }
    // update stare avarie
    for (auto& rail : rails) {
        if (rail.state == RAIL_DAMAGED) {
            rail.damageTimer += deltaTimeSeconds;
            rail.deformPhase += deltaTimeSeconds * 5;
        }
    }
    if (isAutoMoving) {
        // 1. Verificăm dacă mai avem unde să mergem
        if (currentRailIndex < rails.size() - 1) {

            // 2. Incremental progress within the same grid cell (~ fractional Knapsack)
            segmentProgress += trainSpeed * deltaTimeSeconds;

            // 3. Get to the next railway segment
            if (segmentProgress >= 1.0f) {
                segmentProgress = 0;
                currentRailIndex++;
            }

            if (currentRailIndex < rails.size() - 1) {
                const vec2 startPos = rails[currentRailIndex].worldPos;
                const vec2 endPos = rails[currentRailIndex + 1].worldPos;

                // Lerp
                const vec2 currentPos = startPos + (endPos - startPos) * segmentProgress;
                trainPosition = vec3(currentPos.x, currentPos.y, 0);

                const vec2 direction = endPos - startPos;
                trainRotationAngle = atan2(direction.y, direction.x);
            }
        } else {
            currentRailIndex = 0;
        }
    }

    // =========================================================
    // ==                 RENDERING THE TERRAIN               ==
    // =========================================================
    for (const auto& tile : terrain) {

        auto modelMat = mat3(1);
        modelMat *= transform2D::Translate(tile.position.x, tile.position.y);

        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // =========================================================
    // ==                  RENDERING THE RAILS                ==
    // =========================================================
    for (const auto& rail : rails) {

        auto baseMatrix = mat3(1);

        // 1) Mutăm în centrul tile-ului
        baseMatrix *= transform2D::Translate(
            rail.worldPos.x + tileSize / 2.0f,
            rail.worldPos.y + tileSize / 2.0f
        );

        // 2) Rotim
        // baseMatrix *= transform2D::Rotate(rail.rotation);

        // 3) Mutăm înapoi
        baseMatrix *= transform2D::Translate(
            -tileSize / 2.0f,
            -tileSize / 2.0f
        );
        CF halfTile = tileSize / 2.0f;
        if (rail.rotation == RADIANS(90))
            baseMatrix *= transform2D::Translate(2 * halfTile, 0);
        else if (rail.rotation == RADIANS(180))
            baseMatrix *= transform2D::Translate(0, -2 * halfTile);
        else if (rail.rotation == RADIANS(270))
            baseMatrix *= transform2D::Translate(-2 * halfTile, 0);

        baseMatrix *= transform2D::Rotate(rail.rotation);
        // string meshName = rail.isCorner ? "rail_corner" : "rail_plain";

        switch (rail.type) {

            // ────────────────
            case RAIL_PLAIN:
                RenderMesh2D(meshes["rail_plain"], shaders["VertexColor"], baseMatrix);
                break;

                // ────────────────
            case RAIL_BRIDGE:
            {
                mat3 up = baseMatrix;
                up *= transform2D::Translate(0, 7);
                RenderMesh2D(meshes["rail_bridge"], shaders["VertexColor"], up);

                mat3 down = baseMatrix;
                down *= transform2D::Translate(0, -7);
                RenderMesh2D(meshes["rail_bridge"], shaders["VertexColor"], down);
                break;
            }

                // ────────────────
            case RAIL_TUNNEL:
            {
                RenderMesh2D(meshes["rail_tunnel_body"],
                    shaders["VertexColor"], baseMatrix);

                for (int i = 0; i <= 0; i++) {
                    mat3 hole = baseMatrix;
                    hole *= transform2D::Translate(i_to_f(i) * 30, 0);
                    RenderMesh2D(meshes["rail_tunnel_hole"],
                        shaders["VertexColor"], hole);
                }
                break;
            }
        }
        // we finished to render this rail
    }

    modelMatrix = mat3(1);
    modelMatrix *= transform2D::Translate(trainPosition.x, trainPosition.y);

    modelMatrix *= transform2D::Rotate(trainRotationAngle);


    // cabina
    RenderMesh2D(meshes["cabinGreen"], shaders["VertexColor"], modelMatrix);

    // platforma
    mat3 platformMatrix = modelMatrix;
    platformMatrix *= transform2D::Translate(0, -platformHeight);
    RenderMesh2D(meshes["yellow_platform"], shaders["VertexColor"], platformMatrix);

    // corp motor
    mat3 bodyMatrix = modelMatrix;
    bodyMatrix *= transform2D::Translate(squareSide, 0);
    RenderMesh2D(meshes["bodyBlue"], shaders["VertexColor"], bodyMatrix);

    // roți
    mat3 wheelMatrix = modelMatrix;
    wheelMatrix *= transform2D::Translate(wheelDiameter, -wheelDiameter-platformHeight);
    for (int i = 0; i < 7; i++) {
        RenderMesh2D(meshes["wheelRed"], shaders["VertexColor"], wheelMatrix);
        wheelMatrix *= transform2D::Translate(wheelDiameter * 2, 0);
    }
}

void Tema2::FrameEnd() {}


void Tema2::OnInputUpdate(CF deltaTime, int mods)
{
    // Mișcare înainte (W / Săgeata Sus)
    if (window->KeyHold(GLFW_KEY_W) || window->KeyHold(GLFW_KEY_UP))
    {
        // Vectorul de mișcare este bazat pe unghiul de rotație
        CF dx = cos(trainRotationAngle) * movementSpeed * deltaTime;
        CF dy = sin(trainRotationAngle) * movementSpeed * deltaTime;
        trainPosition.x += dx;
        trainPosition.y += dy;
    }

    // Mișcare înapoi (S / Săgeata Jos)
    if (window->KeyHold(GLFW_KEY_S) || window->KeyHold(GLFW_KEY_DOWN))
    {
        CF dx = cos(trainRotationAngle) * movementSpeed * deltaTime;
        CF dy = sin(trainRotationAngle) * movementSpeed * deltaTime;
        trainPosition.x -= dx;
        trainPosition.y -= dy;
    }

    // Rotație stânga (A / Săgeata Stânga)
    if (window->KeyHold(GLFW_KEY_A) || window->KeyHold(GLFW_KEY_LEFT))
    {
        // Rotim trenul în sens antiorar
        trainRotationAngle += rotationSpeed * deltaTime;
    }

    // Rotație dreapta (D / Săgeata Dreapta)
    if (window->KeyHold(GLFW_KEY_D) || window->KeyHold(GLFW_KEY_RIGHT))
    {
        // Rotim trenul în sens orar
        trainRotationAngle -= rotationSpeed * deltaTime;
    }

}
void Tema2::GenerateTerrain()
{
    terrain.clear();

    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {

            TerrainTile tile{};
            tile.position = vec2(i_to_f(x) * tileSize, i_to_f(y) * tileSize);

            // harta: x - orizontala care creste spre stanga
            //        y - verticala care creste inspre in sus
            if ( river(x, y, this) || stream1(x, y, this) || stream2(x, y, this))
                tile.type = STREAM;      // stream
            else if (munte1(x, y) || munte2(x, y) || munte3(x, y))
                tile.type = MOUNTAIN;   // mountain
            else
                tile.type = PLAIN;

            terrain.push_back(tile);
        }
    }
}
void Tema2::GenerateRandomRailPath(CI startX, CI startY)
{
    rails.clear();

    int x = startX;
    int y = startY;

    // 0 -> right; 1 -> left; 2 -> up; 3 -> down
    const std::vector<int> path = {
        1, 1, 1, 2, 2, 2, 0, 0, 0, 3, 3, 3
    };

    // ====================================================
    // 1) Construim toate rail-urile
    // ====================================================
    for (int move : path) {

        if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight)
            break;

        const TerrainType terrainT = terrain[y * mapWidth + x].type;

        x += allDirs[move].x;
        y += allDirs[move].y;

        vec2 worldPos(i_to_f(x) * tileSize, i_to_f(y) * tileSize);

        rails.emplace_back(
            ivec2(x, y),
            worldPos,
            Rail::getRailType(terrainT),
            RAIL_GOOD
        );

        railMask[y][x] = true;
    }

    // ====================================================
    // 2) Calculam directii, colturi si rotatii
    // ====================================================
    for (size_t i = 0; i < rails.size(); i++) {

        ivec2 dirIn(0), dirOut(0);

        if (i > 0)
            dirIn = rails[i].gridPos - rails[i - 1].gridPos;

        if (i < rails.size() - 1)
            dirOut = rails[i + 1].gridPos - rails[i].gridPos;

        // ----------------------------
        // Capete de linie (nu sunt colt)
        // ----------------------------
        if (i == 0 || i == rails.size() - 1) {
            rails[i].isCorner = false;
            rails[i].rotation = (dirOut.x != 0 || dirIn.x != 0)
                ? 0.0f
                : RADIANS(90);
            continue;
        }

        // ----------------------------
        // Segmente drepte
        // ----------------------------
        if (dirIn == dirOut) {
            rails[i].isCorner = false;
            rails[i].rotation = (dirIn.x != 0)
                ? 0.0f
                : RADIANS(90);
            continue;
        }

        // ----------------------------
        // Colturi
        // ----------------------------
        rails[i].isCorner = true;

        // Right -> Up
        if (dirIn == ivec2(1, 0) && dirOut == ivec2(0, 1))
            rails[i].rotation = RADIANS(0);

        // Up -> Left
        else if (dirIn == ivec2(0, 1) && dirOut == ivec2(-1, 0))
            rails[i].rotation = RADIANS(90);

        // Left -> Down
        else if (dirIn == ivec2(-1, 0) && dirOut == ivec2(0, -1))
            rails[i].rotation = RADIANS(180);

        // Down -> Right
        else if (dirIn == ivec2(0, -1) && dirOut == ivec2(1, 0))
            rails[i].rotation = RADIANS(270);

        else {
            // fallback de siguranta (nu ar trebui sa intre)
            rails[i].rotation = 0.0f;
            rails[i].isCorner = false;
        }
    }
}

// void Tema2::GenerateRandomRailPath(CI startX, CI startY)
// {
//     rails.clear();
//
//     int x = startX;
//     int y = startY;
//
//     // path consists of the index of each direction taken at rail step i-th
//     // 0 -> right; 1 -> left; 2 -> up; 3 -> down
//     for (const vector path = { 1, 1, 1, 1, 1, 2, 2, 2, 0, 0, 0, 0, 0, 3, 3, 3};
//                 auto [idx, move] : path | std::views::enumerate) {
//
//         if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight) break;
//
//         const TerrainType terrainT = terrain[y * mapWidth + x].type;
//
//         x += allDirs[move].x;
//         y += allDirs[move].y;
//         cout << '\n' << idx << ". (" << x << ", " << y << ")";
//         const auto wP = vec2(i_to_f(x) * tileSize, i_to_f(y) * tileSize);
//         rails.push_back(Rail({x, y}, wP, Rail::getRailType(terrainT), RAIL_GOOD));
//         railMask[y][x] = true;
//
//         // daca indexul e mai mare ca 0, atunci previous este rail-ul de pe indexul idx-1, altfel scadem fata de oriz
//         ivec2 prev = idx > 0 ? rails[idx-1].gridPos : rails[idx].gridPos - ivec2(1, 0);
//         ivec2 curr = rails[idx].gridPos;
//         // daca indexul e mai mic ca N-1, atunci next este rail-ul de pe indexul idx+1, altfel same orientation
//         ivec2 next = idx < rails.size() - 1 ? rails[idx+1].gridPos : curr + (curr - prev);
//         ivec2 dirIn, dirOut;
//
//         if (idx > 0)
//             dirIn  = ivec2(rails[idx].gridPos.x - rails[idx - 1].gridPos.x,
//                                 rails[idx].gridPos.y - rails[idx - 1].gridPos.y);
//         if (idx < rails.size() - 1)
//             dirOut = ivec2(rails[idx + 1].gridPos.x - rails[idx].gridPos.x,
//                              rails[idx + 1].gridPos.y - rails[idx].gridPos.y);
//         cout << "dirIn: " << dirIn << " dirOut: " << dirOut << "\n";
//
//         if (idx == 0 || idx == path.size() - 1) {
//             cout << "Nu e colt!";
//             rails[idx].isCorner = false;
//             rails[idx].rotation = (dirIn.x != 0) ? 0 : RADIANS(90);
//         } else {
//             rails[idx].isCorner = true;
//             // Right -> Up
//             if (dirIn == ivec2(1,0) && dirOut == ivec2(0,1)) {
//                 rails[idx].rotation = RADIANS(0);
//                 cout << "right->up\n";
//             }
//             // Up -> Left
//             else if (dirIn == ivec2(0,1) && dirOut == ivec2(-1,0)) {
//                 rails[idx].rotation = RADIANS(90);
//                 cout << "up->left\n";
//             }
//             // Left -> Down
//             else if (dirIn == ivec2(-1,0) && dirOut == ivec2(0,-1)) {
//                 rails[idx].rotation = RADIANS(180);
//                 cout << "left->down\n";
//             }
//             // Down -> Right
//             else if (dirIn == ivec2(0,-1) && dirOut == ivec2(1,0)) {
//                 rails[idx].rotation = RADIANS(270);
//                 cout << "down->right\n";
//             }
//
//         } // end else
//     } // end of for
// }

void Tema2::OnKeyPress(int key, int action, int mods) {};
void Tema2::OnKeyRelease(int key, int action, int mods) {};

// Metode de mouse și fereastră (opțional, dar incluse pentru completitudine)
void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {};
void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {};
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {};
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {};
void Tema2::OnWindowResize(int width, int height) {};

int Tema2::getMapHeight() const {
    return this->mapHeight;
}
int Tema2::getMapWidth() const {
    return this->mapWidth;
}
