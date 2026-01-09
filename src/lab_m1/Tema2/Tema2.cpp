#include <iostream>
#include <utility>
#include <iomanip>
#include <ranges>
#include <random>

#include "components/text_renderer.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "lab_m1/Tema1/transform2D.h"
// #include "lab_m1/lab3/object2D.h"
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
float Tema2::segmentProgress(0);
bool Tema2::isAutoMoving = true;
int Tema2::mapWidth = 43;
int Tema2::mapHeight = 24;
std::vector<std::vector<bool>> Tema2::railMask;
ivec2 Tema2::currentGridPos{0, 0};
ivec2 Tema2::nextGridPos{0, 0};

int Tema2::trainX = 0;
int Tema2::trainY = 0;
bool Tema2::isSplitScreen = false;
std::vector<Rail> Tema2::rails;
float Tema2::secStationTimer = 0.0f;
float Tema2::mainStationTimer = 0.0f;

enum class GameState {
    SELECT_PATH,
    RUNNING,
    GAME_OVER
};
auto gameState = GameState::SELECT_PATH;

Tema2::Tema2() : movementSpeed(15.5), translateX(0), translateY(0),
                 scaleX(0.3), scaleY(0.3),
                 gen(random_device{}() + 13), textRenderer(nullptr)
{
    modelMatrix = mat3(0);
    window = Engine::GetWindow();
    left = -5;
    right = 5;
    bottom = -5;
    top = 5;

    fov = 60;
    zNear = 0.01f;
    zFar = 200.0f;

    isPerspective = true;
    projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);

    camera = new implemented::Camera();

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
    pathMask.resize(mapWidth, vector(mapHeight, false));

    resolution = window->GetResolution();
    renderCameraTarget = false;

    camera->Set(vec3(0, 10, 20), vec3(0, 0, 0), vec3(0, 1, 0));
    CF aspectRatio = i_to_f(resolution.x) / i_to_f(resolution.y);
    projectionMatrix = perspective(RADIANS(60), aspectRatio, 0.01f, 200.0f);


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

    constexpr auto ORIGIN = vec3(0, 0, 0);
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
    textRenderer->Load("assets/fonts/Hack-Bold.ttf", 24);
    CreateStationMeshes();

    CreateResourceBarMesh();

    if (!rails.empty()) {
        currentGridPos = rails[0].gridPos;
        nextGridPos    = rails[0].gridPos; // Trenul stă pe loc la început

        // Setăm poziția vizuală inițială în coordonate World
        trainPosition = vec3(i_to_f(currentGridPos.x) * tileSize, i_to_f(currentGridPos.y) * tileSize, 0);

        trainX = currentGridPos.x;
        trainY = currentGridPos.y;
    }
    segmentProgress = 0;
}
void Tema2::CreateResourceBarMesh() {
    constexpr auto ORIGIN = vec3(0, 0, 0);
    AddMeshToList(CreateRectangle("resource_bar_filled_grains", ORIGIN,
            GRAIN_COLOR, 20, 40, true));
    AddMeshToList(CreateRectangle("resource_bar_filled_rock", ORIGIN,
            STONE_COLOR, 20, 40, true));
    AddMeshToList(CreateRectangle("resource_bar_filled_wood", ORIGIN,
            WOOD_COLOR, 20, 40, true));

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
    const auto a = CreateSquare("cabinGreen", ORIGIN,
                        GREEN, squareSide, true);
    const auto b = CreateRectangle("yellow_platform", ORIGIN,
                        YELLOW, platformWidth, platformHeight, true);
    const auto c = CreateRectangle("bodyBlue", ORIGIN,
                        BLUE, bodyBlueWidth, bodyBlueHeight, true);
    const auto d = CreateCircle("wheelRed", ORIGIN, wheelDiameter,
                        RED, true);
    const auto e = CreateRectangle("pinkDot", ORIGIN,
                        PINK, pinkDotSide, pinkDotSide, true);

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
    glDisable(GL_DEPTH_TEST);

    glViewport(margin, margin, miniMapSize, miniMapSize);

    glEnable(GL_SCISSOR_TEST); // activeaza pe planul 'adancime' oY operatia Scissor
    glScissor(margin, margin, miniMapSize, miniMapSize); // taie orice vine inaintea minimap-ului

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // Un gri închis pentru fundal hartă
    glClear(GL_DEPTH_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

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

    glm::mat3 projection2D = glm::mat3(1);
    float scaleFactor = 2.0f / std::max(mapWorldWidth, mapWorldHeight); // Normalizare în intervalul [-1, 1]
    // const mat3 viewMatrix = Scale(finalScale, finalScale);
    glm::mat3 viewMatrix = glm::mat3(1);
    viewMatrix *= Scale(scaleFactor, scaleFactor);
    viewMatrix *= Translate(-mapWorldWidth / 2.0f, -mapWorldHeight / 2.0f);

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
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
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
    if (elapsedTime > 100) {
        movementSpeed = 10.5;
        level = 1;
    }
    if (elapsedTime > 200) {
        movementSpeed = 5.5;
        level = 2;
    }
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
        if (idx < rails.size()) {
            auto modelMat = mat3(1);
            if (idx == 29) {
                modelMat *= Translate(rails[idx].worldPos.x + 15, rails[idx].worldPos.y + 30);
            }
            else if (idx == 57) {
                modelMat *= Translate(rails[idx].worldPos.x + 0, rails[idx].worldPos.y + 30);
            }
            else if (idx == 88) {
                modelMat *= Translate(rails[idx].worldPos.x + 20, rails[idx].worldPos.y + 30);
            }
            RenderMeshEx("station_secondary", "VertexColor", modelMat);
        }
        // cout << '\n';
    }

    // 5. Render Train
    // cout << "direction: " << direction << endl;
    // cout << "x: " << trainPosition.x << ", " << trainPosition.y << endl;

    switch (currentDir) {
        case DIR_LEFT:  {renderTrainToLeft(*this); break;}
        case DIR_RIGHT: {renderTrainToRight(*this); break;}
        case DIR_UP:    {renderTrainToUp(*this); break;}
        case DIR_DOWN:  {renderTrainToDown(*this); break;}
    }

    if (isAutoMoving){
        // trainX
        // trainY
        // cout << "GridX: " << trainX << ", GridY: " << trainY << endl;
    }
    // checkForCross(isAutoMoving);

    // altele
    {
        // 6. Render Minimap (Adjusted for xOffset)
        RenderMinimapSplit(xOffset, deltaTimeSeconds);

        // 7. Render Text (Adjusted for xOffset)
        CI totalSeconds = f_to_i(elapsedTime), minutes = totalSeconds / 60, seconds = totalSeconds % 60;
        stringstream ss1, ss2, ss3;
        ss1 << setfill('0') << setw(2) << minutes << ":" << setfill('0') << setw(2) << seconds;

        // Set viewport back to full half to render text at the correct edge
        glViewport(xOffset, 0, viewWidth, resolution.y);
        textRenderer->RenderText(ss1.str(), i_to_f(viewWidth) - 100.0f, 20.0f, 1.0f, TEXT_WHITE);

        ss2 << fixed << setprecision(1);
        ss2 << setfill('0') << setw(5) << score;
        textRenderer->RenderText(ss2.str(), 20.0f, 20.0f, 1.0f, TEXT_WHITE);

        ss3 << "Level: " << level;
        textRenderer->RenderText(ss3.str(), 20.0f, 25.0f, 1.0f, TEXT_WHITE);
        // 8. Render Resource Bar
        auto resourceBarMat = mat3(1) * Translate(150, 10);
        for (int i = 0; i < 5; ++i) {
            if (i < res.size()) {
                if (res[i] == WOOD) {
                    RenderMeshEx("resource_bar_filled_wood", "VertexColor", resourceBarMat);
                } else if (res[i] == GRAINS) {
                    RenderMeshEx("resource_bar_filled_grains", "VertexColor", resourceBarMat);
                } else if (res[i] == ROCK) {
                    RenderMeshEx("resource_bar_filled_rock", "VertexColor", resourceBarMat);
                }
            }
            else
                RenderMeshEx("resource_bar_empty", "VertexColor",resourceBarMat);
            resourceBarMat *= Translate(30, 0);
        }
    }
    // check for supplying the resources from secondary stations
    for (const auto [idx, station] : views::enumerate(secondaryIndices)) {
        if (MOD(trainX, rails[station].gridPos.x) <= 1 and MOD(trainY, rails[station].gridPos.y) <= 1) {
            isAtStation = true;
            secStationTimer += deltaTimeSeconds;

            resourceLoad(secStationTimer, res, idx);
            break;
        }
    }
    if (MOD(trainX, rails[3].gridPos.x) <= 1 and MOD(trainY, rails[3].gridPos.y) <= 1) {
        mainStationTimer += deltaTimeSeconds;

        resourceUnload(mainStationTimer, res, score);
    }

}
void Tema2::RenderGameOverScreen() const {
    // viewport full
    glViewport(0, 0, resolution.x, resolution.y);

    // fundal negru
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    // text GAME OVER
    textRenderer->RenderText(
        "GAME OVER",
        resolution.x / 2.0f - 150,
        resolution.y / 2.0f + 40,
        1.5f,
        PINK
    );

    // scor
    std::stringstream ss;
    ss << "Score: " << score;

    textRenderer->RenderText(
        ss.str(),
        resolution.x / 2.0f - 120,
        resolution.y / 2.0f - 20,
        1.2f,
        PINK
    );
}

void Tema2::UpdateSelectPath(CF dt)
{
    // fundal joc înghețat / sau negru
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);

    // randare hartă + șine (fără tren)
    RenderEntireScene(0, resolution.x, dt);
    RenderSelectedPath();
    RenderResumeButton();
}
void Tema2::RenderSelectedPath()
{
    for (int x = 0; x < mapWidth; x++) {
        for (int y = 0; y < mapHeight; y++) {
            if (pathMask[x][y]) {
                auto m = mat3(1);
                m *= Translate(x * tileSize, y * tileSize);
                RenderMesh2D(meshes["highlight_tile"], shaders["VertexColor"], m);
            }
        }
    }
}
void Tema2::RenderResumeButton()
{
    auto model = mat3(1);
    model *= Translate(
        resolution.x / 2 - BTN_W / 2,
        40
    );

    RenderMesh2D(meshes["resume_btn"], shaders["VertexColor"], model);

    textRenderer->RenderText("START",
    resolution.x / 2 - BTN_W / 2, 40,
    1.3f, ACCENT);
}

void Tema2::Update(CF deltaTimeSeconds)
{
    switch (gameState) {
        case GameState::SELECT_PATH:
            UpdateSelectPath(deltaTimeSeconds);
            break;
        case GameState::RUNNING:
            UpdateGame(deltaTimeSeconds);
            break;
        case GameState::GAME_OVER:
            RenderGameOverScreen();
            break;
    }
}
void Tema2::UpdateGame(CF deltaTimeSeconds) {
    if (elapsedTime > 30 or score > 100) {
        gameState = GameState::GAME_OVER;
        // RenderGameOverScreen();
        // return;
    }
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
        segmentProgress += movementSpeed * deltaTimeSeconds;
        // cout << "currentGridPos.x: " << currentGridPos.x << ", " << currentGridPos.y << endl;
        if (segmentProgress >= 1.0f) {
            ivec2 oldPos = currentGridPos; // Reținem unde eram pentru a nu ne întoarce
            currentGridPos = nextGridPos;
            segmentProgress = 0;

            // 1. Actualizăm coordonatele grid pentru checkForCross
            trainX = currentGridPos.x;
            trainY = currentGridPos.y;

            // 2. Verificăm dacă suntem într-o intersecție (neighs > 2)
            m1::checkForCross(isAutoMoving);

            // 3. Dacă nu e intersecție, căutăm automat următoarea șină
            if (isAutoMoving) {
                for (const auto& [dx, dy] : m1::dirs) {
                    ivec2 potentialNext = currentGridPos + ivec2(dx, dy);

                    // Condiții: să fie în map, să aibă șină și să NU fie poziția de unde tocmai am venit
                    if (potentialNext.x >= 0 && potentialNext.x < mapWidth &&
                        potentialNext.y >= 0 && potentialNext.y < mapHeight &&
                        railMask[potentialNext.x][potentialNext.y] &&
                        potentialNext != oldPos) {

                        nextGridPos = potentialNext;
                        break; // Am găsit continuarea drumului (linie dreaptă sau curbă simplă)
                        }
                }
            }
        }

        const auto startPos = vec2(i_to_f(currentGridPos.x) * tileSize, i_to_f(currentGridPos.y) * tileSize);
        const auto endPos   = vec2(i_to_f(nextGridPos.x) * tileSize, i_to_f(nextGridPos.y) * tileSize);

        // Liniar interpolation
        const auto currentPos = startPos + (endPos - startPos) * segmentProgress;
        trainPosition = vec3(currentPos.x, currentPos.y, 0);

        // change direction of train rendering
        // if (currentGridPos != nextGridPos) {
        //     //const auto
        direction = endPos - startPos;
        //     trainRotationAngle = atan2(direction.y, direction.x);
        // }
        if (nextGridPos.x > currentGridPos.x) {
            currentDir = DIR_RIGHT;
            trainRotationAngle = RADIANS(0);
        }
        else if (nextGridPos.x < currentGridPos.x) {
            currentDir = DIR_LEFT;
            trainRotationAngle = RADIANS(180);
        }
        else if (nextGridPos.y > currentGridPos.y) {
            currentDir = DIR_UP;
            trainRotationAngle = RADIANS(90);
        }
        else if (nextGridPos.y < currentGridPos.y) {
            currentDir = DIR_DOWN;
            trainRotationAngle = RADIANS(-90);
        }

    }

    // =========================================================
    // ==                       MAIN LOOP                     ==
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
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        constexpr float cameraSpeed = 5.0f;

        if (window->KeyHold(GLFW_KEY_W))
            camera->TranslateForward(cameraSpeed * deltaTime);

        if (window->KeyHold(GLFW_KEY_S))
            camera->TranslateForward(-cameraSpeed * deltaTime);

        if (window->KeyHold(GLFW_KEY_A))
            camera->TranslateRight(-cameraSpeed * deltaTime);

        if (window->KeyHold(GLFW_KEY_D))
            camera->TranslateRight(cameraSpeed * deltaTime);

        if (window->KeyHold(GLFW_KEY_Q))
            camera->TranslateUpward(-cameraSpeed * deltaTime);

        if (window->KeyHold(GLFW_KEY_E))
            camera->TranslateUpward(cameraSpeed * deltaTime);
    }
    if (segmentProgress < 0.05f) {
        //auto
        direction = ivec2(0, 0);

        if (window->KeyHold(GLFW_KEY_W))   direction.y = 1;
        else if (window->KeyHold(GLFW_KEY_S)) direction.y = -1;
        else if ( window->KeyHold(GLFW_KEY_A)) direction.x = -1;
        else if (window->KeyHold(GLFW_KEY_D)) direction.x = 1;

        if (direction != ivec2(0, 0)) {
            if (const ivec2 target = currentGridPos + direction;
                        target.x >= 0 && target.x < mapWidth &&
                        target.y >= 0 && target.y < mapHeight)
                if (railMask[target.x][target.y]) {
                    nextGridPos = target;
                    isAutoMoving = true;
                }
        }
    }
    if (window->KeyHold(GLFW_KEY_SPACE))
        isAutoMoving = !isAutoMoving;
}
void Tema2::GenerateTerrain()
{
    terrain.clear();

    for (int y = 0; y < mapHeight; y++) {
        for (int x = 0; x < mapWidth; x++) {

            TerrainTile tile{};
            tile.position = vec2(i_to_f(x) * tileSize, i_to_f(y) * tileSize);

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
            rails[i].rotation = dirOut.x || dirIn.x ? 0.0f : RADIANS(90);
            continue;
        }

        // ===================== Segmente drepte =====================
        if (dirIn == dirOut) {
            rails[i].rotation = dirIn.x ? 0.0f : RADIANS(90);
            continue;
        }

        // ========================= Colturi =========================


        if (tie(dirIn.x, dirOut.y) == pair(-1, 1)
                || tie(dirIn.y, dirOut.x) == pair(-1, 1))
            rails[i].rotation = RADIANS(0); // Stânga → Jos SAU Sus → Dreapta
        else if (tie(dirIn.y, dirOut.x) == pair(1, 1)
                || tie(dirIn.x, dirOut.y) == pair(-1, -1))
            rails[i].rotation = RADIANS(90); // Jos → Dreapta SAU Stânga → Sus
        else if (tie(dirIn.x, dirOut.y) == pair(1, -1)
                || tie(dirIn.y, dirOut.x) == pair(1, -1))
            rails[i].rotation = RADIANS(180); // Dreapta → Sus SAU Jos → Stânga
        else if ((dirIn.y == -1 && dirOut.x == -1)
                || tie(dirIn.x, dirOut.y) == pair(1, 1))
            rails[i].rotation = RADIANS(270); // Sus → Stânga SAU Dreapta → Jos
    }
}
void Tema2::OnKeyPress(CI key, int mods) {
}
void Tema2::OnKeyRelease(CI key, int mods) {
    if (key == GLFW_KEY_H and hKeyCooldown <= 0){// and action == GLFW_PRESS and hKeyCooldown <= 0) {
        isSplitScreen = !isSplitScreen;
        hKeyCooldown = H_COOLDOWN_MAX;
    }
}

// Metode de mouse și fereastră (opțional, dar incluse pentru completitudine)
void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {}
void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {
    // mouseY = resolution.y - mouseY;
    cout << "mouseX: " << mouseX << ", mouseY: " << mouseY << endl;
    cout << "X: [" << resolution.x / 2 - BTN_W / 2 << ", " << resolution.x / 2 + BTN_W / 2 << "]\n";
    cout << "Y: [" << 40 << ", " << 40 + BTN_H << "]\n";
    if (gameState != GameState::SELECT_PATH)
        return;

    // click pe Resume
    if (mouseX >= resolution.x / 2 - BTN_W / 2 &&
        mouseX <= resolution.x / 2 + BTN_W / 2 &&
        mouseY >= 40 && mouseY <= 40 + BTN_H)
    {
        gameState = GameState::RUNNING;
        isAutoMoving = true;
        return;
    }


    // click pe hartă → select path
    CI gx = mouseX / tileSize;

    if (CI gy = mouseY / tileSize; gx >= 0 && gx < mapWidth &&
                gy >= 0 && gy < mapHeight && railMask[gx][gy]) {
        pathMask[gx][gy] = !pathMask[gx][gy];
    }
}
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height) {}

int Tema2::getMapHeight() {
    return mapHeight;
}
int Tema2::getMapWidth() {
    return mapWidth;
}
