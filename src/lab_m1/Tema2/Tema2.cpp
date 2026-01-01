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
#include "SgDraw.h"
#define CA const auto;

using namespace transform2D;
using namespace ob2D;
using namespace std;
using namespace m1;

Tema2::Tema2() : movementSpeed(0), rotationSpeed(0), translateX(0), translateY(0),
                 scaleX(1.2), scaleY(1.2), angularStep(0), mapWidth(43), mapHeight(24),
                 gen(std::random_device{}() + 13), textRenderer(nullptr)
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

    railMask.resize(mapHeight, vector(mapWidth, false));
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
}

void Tema2::CreateStationMeshes() {
    // ==========================================================
    // 1. GARA SECUNDARA
    // using namespace SecondaryStation
    {
        const vector vertices = SecondaryStation::getVertices(tileSize);
        const vector<unsigned int> indices = MainStation::getIndices();

        const auto secondaryStation = new Mesh("station_secondary");
        secondaryStation->InitFromData(vertices, indices);
        meshes["station_secondary"] = secondaryStation;
    }

    // 2. GARA PRINCIPALA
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
void Tema2::RenderMinimap(float deltaTimeSeconds) {
    // 1. Parametri Minimap
    constexpr int miniMapSize = 380;
    constexpr int borderSize = 2; // Grosimea conturului
    constexpr int margin = 20;     // Distanța de marginea ecranului (stânga-jos)

    // 2. DESENAREA CONTURULUI
    glViewport(0, 0, resolution.x, resolution.y);
    glClear(GL_DEPTH_BUFFER_BIT);

    auto borderMat = mat3(1);
    borderMat *= Translate(margin - borderSize/2.0f, margin - borderSize/2.0f);
    borderMat *= Scale(miniMapSize + borderSize, miniMapSize + borderSize);
    RenderMesh2D(meshes["minimap_border"], shaders["VertexColor"], borderMat);

    // 3. SETARE VIEWPORT MINIMAP (Stânga-Jos)
    glViewport(margin, margin, miniMapSize, miniMapSize);
    glClear(GL_DEPTH_BUFFER_BIT);

    // 4. CALCULARE SCALARE CONȚINUT
    CF mapWorldWidth = i_to_f(mapWidth) * tileSize;
    CF mapWorldHeight = i_to_f(mapHeight) * tileSize;
    CF finalScale = i_to_f(miniMapSize) / std::max(mapWorldWidth, mapWorldHeight);

    const mat3 viewMatrix = Scale(finalScale, finalScale);

    // 5. RANDARE TEREN
    for (const auto& tile : terrain) {
        auto modelMat = viewMatrix;
        modelMat *= Translate(tile.position.x, tile.position.y);
        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // 6. RANDARE ȘINE
    for (const auto& rail : rails) {
        auto modelMat = viewMatrix;
        modelMat *= Translate(rail.worldPos.x, rail.worldPos.y);
        modelMat *= Rotate(rail.rotation);
        RenderMesh2D(meshes["rail_plain"], shaders["VertexColor"], modelMat);
    }

    // 7. RANDARE TREN (Săgeată)
    auto trainMiniMat = viewMatrix;
    trainMiniMat *= Translate(trainPosition.x + tileSize/2, trainPosition.y + tileSize/2);
    trainMiniMat *= Rotate(trainRotationAngle - RADIANS(180));
    trainMiniMat *= Scale(3.0f, 3.0f); // Săgeată mai mare pentru vizibilitate
    RenderMesh2D(meshes["arrow_train"], shaders["VertexColor"], trainMiniMat);

    // 8. Resetare Viewport la scena principală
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
void Tema2::Update(CF deltaTimeSeconds)
{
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

    glViewport(0, 0, resolution.x, resolution.y);
    // =========================================================
    // ==                 RENDERING THE TERRAIN               ==
    for (const auto& tile : terrain) {

        auto modelMat = mat3(1);
        modelMat *= Translate(tile.position.x, tile.position.y);

        if (const auto mesh = sgDraw::drawTerrain(meshes, tile))
            RenderMesh2D(mesh, shaders["VertexColor"], modelMat);
    }

    // =========================================================
    // ==                  RENDERING THE RAILS                ==
    for (auto & rail : rails) {
        switch (rail.type) {
        case RAIL_PLAIN:
            renderRailPlain(*this, rail);
            break;
        case RAIL_BRIDGE:
            renderRailBridge(*this, rail);
            break;
        case RAIL_TUNNEL:
            renderRailTunnel(*this, rail);
            break;
        }
    }

    // modelMatrix *= Rotate(trainRotationAngle - RADIANS(180));

    // =========================================================
    // ==                  RENDERING THE TRAIN                ==
    if (trainRotationAngle == RADIANS(180)) { // mers inspre stanga
        renderTrainToLeft(*this);
    } else if (trainRotationAngle == RADIANS(90)) { // mers in sus
        renderTrainToUp(*this);
    } else if (trainRotationAngle == RADIANS(-90)) { // mers in jos
        renderTrainToDown(*this);
    } else if (trainRotationAngle == RADIANS(0)) {
        renderTrainToRight(*this);
    }
    // =========================================================
    // ==                  RANDARE MINIMAP                    ==
    glClear(GL_DEPTH_BUFFER_BIT);
    RenderMinimap(deltaTimeSeconds);
    // =========================================================
    // ==                  RANDARE TEXT (ULTIMUL!)            ==
    glViewport(0, 0, resolution.x, resolution.y);

    // Formatare timp (minute:secunde)
    CI totalSeconds = f_to_i(elapsedTime), minutes = totalSeconds / 60, seconds = totalSeconds % 60;

    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << minutes << ":"
       << std::setfill('0') << std::setw(2) << seconds;

    // Randare text în dreapta sus
    textRenderer->RenderText(ss.str(),i_to_f(resolution.x) - 100.0f, 20.0f, 1.0f, TEXT_WHITE);
    {
        auto modelMat = mat3(1);
        modelMat *= Translate(rails[0].worldPos.x + 20, rails[0].worldPos.y + 20);
        RenderMesh2D(meshes["station_main"], shaders["VertexColor"], modelMat);
    }

    // 2. Randare Gări Secundare (3 instanțe în puncte diferite ale traseului)
    for (const vector secondaryIndices = { 10, 25, 40 }; int idx : secondaryIndices) {
        if (idx < rails.size()) {
            auto modelMat = mat3(1);
            modelMat *= Translate(rails[idx].worldPos.x + 20, rails[idx].worldPos.y + 20);
            RenderMesh2D(meshes["station_secondary"], shaders["VertexColor"], modelMat);
        }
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

        railMask[y][x] = true;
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
void Tema2::OnKeyPress(CI key, int action, int mods) {
    if (key == GLFW_KEY_H and action == GLFW_PRESS) {
        // TODO
    }
}
void Tema2::OnKeyRelease(int key, int action, int mods) {
    if (key == GLFW_KEY_H) {
        // TODO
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
