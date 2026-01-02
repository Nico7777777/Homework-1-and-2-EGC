#include <iostream>
#include <iomanip>
#include <ranges>
#include <random>

#include "components/text_renderer.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "lab_m1/Tema1/transform2D.h"
#include "lab_m1/lab3/object2D.h"
#include "lab_m1/Tema1/ob2D.h"
#include "helpers.h"
#include "utils.h"
#include "Tema2.h"

#include <fstream>

#include "SgDraw.h"
#define CA const auto;

using namespace transform2D;
using namespace ob2D;
using namespace std;
using namespace m1;

float Tema2::hKeyCooldown(0.0f);
float Tema2::H_COOLDOWN_MAX(0.8f);
float Tema2::trainSpeed(2.0f);
float Tema2::segmentProgress(0);
bool Tema2::isAutoMoving = true;
int Tema2::currentRailIndex(0);
int Tema2::mapWidth = 43;
int Tema2::mapHeight = 24;
std::vector<std::vector<bool>> Tema2::railMask;
int Tema2::trainX = 0;
int Tema2::trainY = 0;
bool Tema2::isSplitScreen = false;
std::vector<Rail> Tema2::rails;

Tema2::Tema2() : movementSpeed(10.2), rotationSpeed(0), translateX(0), translateY(0),
                 scaleX(1.2), scaleY(1.2), angularStep(0),
                 gen(random_device{}() + 13), textRenderer(nullptr)
{
    modelMatrix = mat3(0);
    window = Engine::GetWindow();

    // ============================= train composition ==========================
    initializeTrainDrawParams(*this);
    dis = uniform_int_distribution(0, INT_MAX);
}
void drawVagon() {

}
Tema2::~Tema2() {
    if (textRenderer) {
        delete textRenderer;
        textRenderer = nullptr;
    }
}
void Tema2::Init() {
    // Tema2::isSplitScreen = false;
    resolution = window->GetResolution();
    const auto camera = GetSceneCamera();
    camera->SetOrthographic(0,
        i_to_f(resolution.x), 0,
        i_to_f(resolution.y), 0.01f, 400);
    constexpr auto ORIGIN = vec3(0, 0, 0);
    camera->SetPosition(vec3(0, 0, 50));
    camera->SetRotation(ORIGIN);
    camera->Update();
    GetCameraInput()->SetActive(false);

    // =================== DEFINIRE MESH SĂGEATĂ (MINIMAP) ===================
    {
        // Dimensiuni pentru săgeata de pe minimap (ajustează după gust)
        constexpr float arrowLength = 40.0f, arrowWidth = 25.0f;
        constexpr auto arrowColor = vec3(1, 0, 0); // Roșu aprins (RED)

        const vector vertices = {
            VertexFormat(vec3(arrowLength / 2.0f, 0, 0), arrowColor),
            VertexFormat(vec3(-arrowLength / 2.0f,  arrowWidth / 2.0f, 0), arrowColor),
            VertexFormat(vec3(-arrowLength / 2.0f, -arrowWidth / 2.0f, 0), arrowColor)
        };

        const vector<unsigned int> indices = {0, 1, 2};
        const auto arrowMesh = new Mesh("arrow_train");
        arrowMesh->InitFromData(vertices, indices);

        meshes["arrow_train"] = arrowMesh;
    }

    AddMeshToList( // ================= PLAIN terrain =====================
        CreateRectangle( "terrain_plain", ORIGIN,
            PLAIN_GREEN, tileSize, tileSize, true));
    AddMeshToList( // ================ WATER terrain ======================
        CreateRectangle( "terrain_water", ORIGIN,
            WATER_BLUE, tileSize, tileSize, true));
    AddMeshToList( // ================= MOUNTAIN terrain ==================
        CreateRectangle( "terrain_mountain", ORIGIN,
            MOUNTAIN_BROWN, tileSize, tileSize, true));

    // ========================= miniMap contour =========================
    AddMeshToList(CreateSquare("minimap_border", ORIGIN, vec3(1, 1, 1), .3f, true));

    // Initialize angularStep
    angularStep = 0;
    drawLocomotive();
    drawLocomotiveBack();
    GenerateTerrain();

    railMask.resize(mapWidth, vector(mapHeight, false));

    GenerateRandomRailPath(trainX, trainY);

    // ================= RAILS =================
    AddMeshToList(CreateRectangle("rail_plain", // regular one -> STRAIGHT shaped
        ORIGIN, REGULAR_RAIL, tileSize, tileSize, true));
    AddMeshToList(CreateRectangle("rail_corner", ORIGIN,
        REGULAR_RAIL, tileSize, tileSize, true));
    AddMeshToList(CreateRectangle("rail_bridge", // pod (linie)
        ORIGIN, WATER_RAIL1, tileSize, tileSize, true));
    AddMeshToList(CreateRectangle("rail_tunnel_body", // tunel corp
        ORIGIN, WATER_RAIL2, tileSize, tileSize, true));
    AddMeshToList(CreateRectangle("rail_tunnel_hole", // tunel gol
        ORIGIN, MOUNTAIN_RAIL, 20, true));

    textRenderer = new gfxc::TextRenderer(window->props.selfDir, resolution.x, resolution.y);
    textRenderer->Load("assets/fonts/Hack-Bold.ttf", 28);
    CreateStationMeshes();

    CreateResourceBarMesh();
}
void Tema2::CreateResourceBarMesh() {
    constexpr auto ORIGIN = vec3(0, 0, 0);
    AddMeshToList(CreateRectangle("resource_bar_filled", ORIGIN,
        DARK_GRAY, tileSize, tileSize, true));
    AddMeshToList(CreateRectangle("resource_bar_empty", ORIGIN,
            DARK_GRAY, 20, 40, false));
}
void Tema2::CreateStationMeshes() {
    // ===========================================================
    // ==                  1. GARA SECUNDARA                    ==
    {
        const vector vertices = SecondaryStation::getVertices(tileSize);
        const vector<unsigned int> indices = SecondaryStation::getIndices();

        const auto secondaryStation = new Mesh("station_secondary");
        secondaryStation->InitFromData(vertices, indices);
        meshes["station_secondary"] = secondaryStation;
    }
    // ===========================================================
    // ==                  1. GARA PRINCIPALA                   ==
    {
        const vector vertices = MainStation::getVertices(tileSize);
        const vector<unsigned int> indices = MainStation::getIndices();

        const auto mainStation = new Mesh("station_main");
        mainStation->InitFromData(vertices, indices);
        meshes["station_main"] = mainStation;
    }
}
void Tema2::drawLocomotive() {
    constexpr auto ORIGIN = vec3(0, 0, 0);
    const auto a = CreateSquare("cabinGreen", ORIGIN, GREEN, squareSide, true);
    const auto b = CreateRectangle("yellow_platform", ORIGIN,
                        YELLOW, platformWidth, platformHeight, true);
    const auto c = CreateRectangle("bodyBlue", ORIGIN,
                        BLUE, bodyBlueWidth, bodyBlueHeight, true);
    const auto d = CreateCircle("wheelRed", ORIGIN, wheelDiameter, RED, true);
    const auto e = CreateRectangle("pinkDot", ORIGIN, PINK, pinkDotSide, pinkDotSide, true);

    meshes["cabinGreen"] = a;       AddMeshToList(a);
    meshes["yellow_platform"] = b;  AddMeshToList(b);
    meshes["bodyBlue"] = c;         AddMeshToList(c);
    meshes["wheelRed"] = d;         AddMeshToList(d);
    meshes["pinkDot"] = e;          AddMeshToList(e);
}
void Tema2::drawLocomotiveBack() {
    constexpr auto ORIGIN = vec3(0, 0, 0);
    const auto a = CreateRectangle("cabinGreenBack", ORIGIN,
                    GREEN, squareSide, squareSide, true);
    const auto b = CreateRectangle("yellow_platformBack", ORIGIN,
                        YELLOW, squareSide, platformHeight, true);
    const auto c = CreateCircle("bodyBlueBack", ORIGIN, 8, BLUE, true);
    const auto d = CreateCircle("pinkDotBack", ORIGIN, 3, PINK, true);
    const auto e = CreateRectangle("wheelRedBack", ORIGIN,
                        RED, 4, wheelDiameter, true);

    meshes["cabinGreenBack"] = a;       AddMeshToList(a);
    meshes["yellow_platformBack"] = b;  AddMeshToList(b);
    meshes["bodyBlueBack"] = c;         AddMeshToList(c);
    meshes["pinkDotBlueBack"] = d;      AddMeshToList(d);
    meshes["wheelRedBack"] = e;         AddMeshToList(e);
}
void Tema2::RenderMinimap() {
    // 1. Parametri Minimap
    constexpr int miniMapSize = 380;
    constexpr int borderSize = 2;
    constexpr int margin = 20;

    // 2. DRAWING CONTOUR
    glViewport(0, 0, resolution.x, resolution.y);
    glClear(GL_DEPTH_BUFFER_BIT);

    auto borderMat = mat3(1);
    borderMat *= Translate(margin - borderSize/2.0f, margin - borderSize/2.0f);
    borderMat *= Scale(miniMapSize + borderSize, miniMapSize + borderSize);
    RenderMesh2D(meshes["minimap_border"], shaders["VertexColor"], borderMat);

    // 3. SETTING VIEWPORT MINIMAP (bottom-left)
    glViewport(margin, margin, miniMapSize, miniMapSize);
    glClear(GL_DEPTH_BUFFER_BIT);

    // 4. CALCULATING THE SCALING
    CF mapWorldWidth = i_to_f(mapWidth) * tileSize;
    CF mapWorldHeight = i_to_f(mapHeight) * tileSize;
    CF finalScale = i_to_f(miniMapSize) / std::max(mapWorldWidth, mapWorldHeight);

    const mat3 viewMatrix = Scale(finalScale, finalScale);

    // 5. TERRAIN RENDERING
    for (const auto& tile : terrain) {
        auto modelMat = viewMatrix;
        modelMat *= Translate(tile.position.x, tile.position.y);
        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // 6. RAILS RENDERING
    for (const auto& rail : rails) {
        auto modelMat = viewMatrix;
        modelMat *= Translate(rail.worldPos.x, rail.worldPos.y);
        modelMat *= Rotate(rail.rotation);
        RenderMesh2D(meshes["rail_plain"], shaders["VertexColor"], modelMat);
    }

    // 7. TRAIN RENDERING
    auto trainMiniMat = viewMatrix;
    trainMiniMat *= Translate(trainPosition.x + tileSize/2, trainPosition.y + tileSize/2);
    trainMiniMat *= Rotate(trainRotationAngle - RADIANS(180));
    trainMiniMat *= Scale(3.0f, 3.0f); // Săgeată mai mare pentru vizibilitate
    RenderMeshEx("arrow_train", "VertexColor", trainMiniMat);

    // 8. Resetting the Viewport's scale
    glViewport(0, 0, resolution.x, resolution.y);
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

void Tema2::RenderMinimapSplit(CI xOffset, float deltaTimeSeconds) {
    constexpr int baseMapHeight = 200; // Reduced size for split screen
    constexpr int margin = 10;

    CI currentMapWidth = isSplitScreen ? baseMapHeight : baseMapHeight * 2;
    CI currentMapHeight = isSplitScreen ? baseMapHeight : baseMapHeight * 2;

    // Set viewport relative to the current game half
    glViewport(xOffset + margin, margin, currentMapWidth, currentMapHeight);
    glClear(GL_DEPTH_BUFFER_BIT);

    CF finalScale = i_to_f(baseMapHeight) / std::max(i_to_f(mapWidth) * tileSize, i_to_f(mapHeight) * tileSize);
    const mat3 viewMatrix = Scale(finalScale, finalScale);

    for (const auto& tile : terrain) {
        auto modelMat = viewMatrix * Translate(tile.position.x, tile.position.y);
        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // Render Train Indicator
    auto trainMiniMat = viewMatrix * Translate(trainPosition.x + tileSize/2, trainPosition.y + tileSize/2);
    trainMiniMat *= Rotate(trainRotationAngle - RADIANS(180)) * Scale(3.0f, 3.0f);
    RenderMesh2D(meshes["arrow_train"], shaders["VertexColor"], trainMiniMat);
}
void Tema2::RenderEntireScene(CI xOffset, CI viewWidth, CF deltaTimeSeconds) {
    // 1. Set the main viewport for this "half" of the screen
    glViewport(xOffset, 0, viewWidth, resolution.y);

    // 2. Render Terrain
    for (const auto& tile : terrain) {
        auto modelMat = mat3(1);
        modelMat *= Translate(tile.position.x, tile.position.y);
        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // 3. Render Rails
    for (auto & rail : rails)
        switch (rail.type) {
            case RAIL_PLAIN:  renderRailPlain(*this, rail);  break;
            case RAIL_BRIDGE: renderRailBridge(*this, rail); break;
            case RAIL_TUNNEL: renderRailTunnel(*this, rail); break;
        }

    // 4. Render Stations
    auto mainStationMat = mat3(1);
    mainStationMat *= Translate(rails[3].worldPos.x + 10, rails[3].worldPos.y + 30);
    RenderMeshEx("station_main", "VertexColor", mainStationMat);

    for (const size_t idx : secondaryIndices) {
        cout << idx << ", ";
        if (idx < rails.size()) {
            auto modelMat = mat3(1);
            if (idx == 29)
                modelMat *= Translate(rails[idx].worldPos.x + 15, rails[idx].worldPos.y + 30);
            else if (idx == 57)
                modelMat *= Translate(rails[idx].worldPos.x + 0, rails[idx].worldPos.y + 30);
            else if (idx == 88)
                modelMat *= Translate(rails[idx].worldPos.x + 20, rails[idx].worldPos.y + 30);

            RenderMeshEx("station_secondary", "VertexColor", modelMat);
        }
        cout << '\n';
    }

    // 5. Render Train
    if (trainRotationAngle == RADIANS(180))      renderTrainToLeft(*this);
    else if (trainRotationAngle == RADIANS(90))  renderTrainToUp(*this);
    else if (trainRotationAngle == RADIANS(-90)) renderTrainToDown(*this);
    else if (trainRotationAngle == RADIANS(0))   renderTrainToRight(*this);

    if (isAutoMoving and currentRailIndex < rails.size()) {
        trainX = rails[currentRailIndex].gridPos.x;
        trainY = rails[currentRailIndex].gridPos.y;
    }
    checkForCross(*this, isAutoMoving);

    // 6. Render Minimap (Adjusted for xOffset)
    RenderMinimapSplit(xOffset, deltaTimeSeconds);

    // 7. Render Text (Adjusted for xOffset)
    CI totalSeconds = f_to_i(elapsedTime), minutes = totalSeconds / 60, seconds = totalSeconds % 60;
    stringstream ss;
    ss << setfill('0') << setw(2) << minutes << ":" << setfill('0') << setw(2) << seconds;

    // Set viewport back to full half to render text at the correct edge
    glViewport(xOffset, 0, viewWidth, resolution.y);
    textRenderer->RenderText(ss.str(), i_to_f(viewWidth) - 100.0f, 20.0f, 1.0f, TEXT_WHITE);

    // 8. Render Resource Bar
    auto resourceBarMat = mat3(1) * Translate(150, 10);
    for (int i = 0; i < 5; ++i) {
        if (i < quantity)
            RenderMeshEx("resource_bar_filled", "VertexColor", resourceBarMat);
        else
            RenderMeshEx("resource_bar_empty", "VertexColor",resourceBarMat);
        resourceBarMat *= Translate(30, 0);
    }
}

void Tema2::Update(CF deltaTimeSeconds)
{
    if (hKeyCooldown > 0)
        hKeyCooldown -= deltaTimeSeconds;
    elapsedTime += deltaTimeSeconds;
    static float damageAccum = 0;
    damageAccum += deltaTimeSeconds;
    // =========================================================
    // ==                    DAMAGE CHECKING                  ==
    if (damageAccum > 1.0f) { // 1 check/sec
        damageAccum = 0;

        // enhanced-for using enumeration over standard library templated vector
        for (auto [idx, rail] : rails | std::views::enumerate ) {
            if (rail.state == RAIL_GOOD) {
                if (constexpr float p = 0.07f; i_to_f(dis(gen) / RAND_MAX) < p) {
                    rail.state = RAIL_DAMAGED;
                    rail.damageTimer = 0;
                }
            }
            // else continue, if already damaged
        }
    }
    // update stare avarie
    for (auto& rail : rails) {
        if (rail.state == RAIL_DAMAGED) {
            rail.damageTimer += deltaTimeSeconds;
            rail.deformPhase += deltaTimeSeconds * 5;
        }
    }

    // =========================================================
    // ==                     RAIL UPDATING                   ==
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

    if (isSplitScreen) {
        CI halfWidth = resolution.x / 2;
        // Draw Left Game
        RenderEntireScene(0, halfWidth, deltaTimeSeconds);
        // Draw Right Game
        RenderEntireScene(halfWidth, halfWidth, deltaTimeSeconds);
    } else {
        // Draw only on the Left side as requested
        RenderEntireScene(0, resolution.x, deltaTimeSeconds);
    }
}

void Tema2::FrameEnd() {}


void Tema2::OnInputUpdate(CF deltaTime, int mods)
{
    if (window->KeyHold(GLFW_KEY_W) || window->KeyHold(GLFW_KEY_UP))
    {
        cout << "W\n";
        if (railMask[trainX][trainY + 1]) {
            trainY++;
            isAutoMoving = true;
        }
    }
    if (window->KeyHold(GLFW_KEY_S) || window->KeyHold(GLFW_KEY_DOWN))
    {
        cout << "S\n";
        if (railMask[trainX][trainY - 1]) {
            trainY--;
            isAutoMoving = true;
        }
    }
    if (window->KeyHold(GLFW_KEY_A) || window->KeyHold(GLFW_KEY_LEFT))
    {
        cout << "A\n";
        if (railMask[trainX - 1][trainY]) {
            trainX--;
            isAutoMoving = true;
        }
    }
    if (window->KeyHold(GLFW_KEY_D) || window->KeyHold(GLFW_KEY_RIGHT))
    {
        cout << "D\n";
        if (railMask[trainX + 1][trainY]) {
            trainX++;
            isAutoMoving = true;
        }
    }

    if (window->KeyHold(GLFW_KEY_H)) {
        isSplitScreen = !isSplitScreen;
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
void Tema2::GenerateRandomRailPath(CI startX, CI startY) const {
    rails.clear();

    int x = startX;
    int y = startY;

    // ====================================================
    // 1) Construim toate rail-urile
    for (auto [idx, move] : path | std::views::enumerate) {
        x += allDirs[move].x;
        y += allDirs[move].y;

        if (x < 0 || x >= mapWidth || y < 0 || y >= mapHeight)
            break;

        const TerrainType terrainT = terrain[y * mapWidth + x].type;
        vec2 worldPos(i_to_f(x) * tileSize, i_to_f(y) * tileSize);

        rails.emplace_back(
            ivec2(x, y), worldPos,
            Rail::getRailType(terrainT), RAIL_GOOD
        );

        railMask[x][y] = true;
    }

    // ====================================================
    // 2) Calculam directii, colturi si rotatii
    for (size_t i = 0; i < rails.size(); i++) {

        ivec2 dirIn(0), dirOut(0);

        if (i > 0)
            dirIn = rails[i].gridPos - rails[i - 1].gridPos;

        if (i < rails.size() - 1)
            dirOut = rails[i + 1].gridPos - rails[i].gridPos;

        // Capete de linie (nu sunt colt)
        if (i == 0 || i == rails.size() - 1) {
            rails[i].isCorner = false;
            rails[i].rotation = dirOut.x || dirIn.x ? 0.0f : RADIANS(90);
            continue;
        }

        // ===================== Segmente drepte =====================
        if (dirIn == dirOut) {
            rails[i].isCorner = false;
            rails[i].rotation = dirIn.x ? 0.0f : RADIANS(90);
            continue;
        }

        // ========================= Colturi =========================
        rails[i].isCorner = true;

        // Stânga → Jos SAU Sus → Dreapta
        if ((dirIn.x == -1 && dirOut.y == 1) || (dirIn.y == -1 && dirOut.x == 1)) {
            rails[i].rotation = RADIANS(0);
        }
        // Jos → Dreapta SAU Stânga → Sus
        else if ((dirIn.y == 1 && dirOut.x == 1) || (dirIn.x == -1 && dirOut.y == -1)) {
            rails[i].rotation = RADIANS(90);
        }
        // Dreapta → Sus SAU Jos → Stânga
        else if ((dirIn.x == 1 && dirOut.y == -1) || (dirIn.y == 1 && dirOut.x == -1)) {
            rails[i].rotation = RADIANS(180);
        }
        // Sus → Stânga SAU Dreapta → Jos
        else if ((dirIn.y == -1 && dirOut.x == -1) || (dirIn.x == 1 && dirOut.y == 1)) {
            rails[i].rotation = RADIANS(270);
        }
    }
}
void Tema2::OnKeyPress(CI key, int mods) {
    // cout << "OnKeyPress : " << key << "\n";
    // int nextX = trainX;
    // int nextY = trainY;
    //
    // if (key == GLFW_KEY_W) {nextY++; cout <<"W\n";}
    // else if (key == GLFW_KEY_S) {nextY--; cout <<"S\n";}
    // else if (key == GLFW_KEY_A) {nextX--; cout <<"A\n";}
    // else if (key == GLFW_KEY_D) {nextX++; cout <<"D\n";}
    // else return; // Altă tastă
    //
    // // 1. Verificăm limitele hărții
    // if (nextX < 0 || nextX >= mapWidth || nextY < 0 || nextY >= mapHeight) return;
    //
    // // 2. Verificăm existența șinei cu indexare [Y][X]
    // if (railMask[nextY][nextX]) {
    //     // 3. Căutăm șina în vectorul 'rails' pentru a actualiza mișcarea automată
    //     for (int i = 0; i < rails.size(); i++) {
    //         if (rails[i].gridPos.x == nextX && rails[i].gridPos.y == nextY) {
    //             currentRailIndex = i;     // Setăm noul segment de drum
    //             segmentProgress = 0.0f;    // Resetăm progresul pe segment
    //             trainX = nextX;
    //             trainY = nextY;
    //             isAutoMoving = true;
    //             break;
    //         }
    //     }
    // }
}
void Tema2::OnKeyRelease(CI key, int mods) {
    if (key == GLFW_KEY_H and hKeyCooldown <= 0){// and action == GLFW_PRESS and hKeyCooldown <= 0) {
        isSplitScreen = !isSplitScreen;
        hKeyCooldown = H_COOLDOWN_MAX;
    }
}

// Metode de mouse și fereastră (opțional, dar incluse pentru completitudine)
void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {}
void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height) {}

int Tema2::getMapHeight() const {
    return this->mapHeight;
}
int Tema2::getMapWidth() const {
    return this->mapWidth;
}
