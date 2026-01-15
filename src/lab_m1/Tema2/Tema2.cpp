#include "lab_m1/Tema2/Tema2.h"

#include <iostream>
#include <iomanip>

#include "lab_m1/lab5/lab_camera.h"
#include <vector>
#include <string>

#include "SgDraw.h"
#include "utils.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "lab_m1/Tema1/transform2D.h"
#include "lab_m1/Tema1/ob2D.h"

using namespace ob2D;
using namespace std;
using namespace m1;


Tema2::Tema2()
{
    trainYaw = 0.0f;
    targetYaw = 0.0f;
    prevYaw = 0.0f;

    projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);

    camera = new implemented::Camera();
    minimapCamera = new implemented::Camera();

    // Parametri proiecție
    left = -5.0f;   right = 5.0f;
    bottom = -5.0f; top = 5.0f;
    zNear = 0.01f;  zFar = 200.0f;
    fov = 60.0f;


    renderCameraTarget = false;

    isPerspective = true;
    projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
    game_matrix = static_cast<TerrainType **>(malloc(plateau_length * sizeof(TerrainType *)));
    for (int i = 0; i < plateau_length; i++)
        game_matrix[i] = new TerrainType[plateau_width];

    // ===== POPULEAZĂ MATRICEA DE TEREN CORECT =====
    for (int i = 0; i < plateau_width; i++) {      // i = coloană (width)
        for (int j = 0; j < plateau_length; j++) { // j = rând (length)

            if (river(i, j) or stream1(i, j) or stream2(i, j))
                game_matrix[j][i] = STREAM;  // [rând][coloană] = [j][i]
            else if (munte1(i, j) or munte2(i, j) or munte3(i, j))
                game_matrix[j][i] = MOUNTAIN;
            else
                game_matrix[j][i] = PLAIN;
        }
    }

    auto currentPos = vec2(13, 7);  // (rând, coloană) = (j, i)

    for (CI move : path) {
        if (move == 0)      currentPos.y += 1; // Right (coloană++)
        else if (move == 1) currentPos.y -= 1; // Left (coloană--)
        else if (move == 2) currentPos.x -= 1; // Up (rând--)
        else if (move == 3) currentPos.x += 1; // Down (rând++)

        // Verificare limite
        if (currentPos.x >= 0 && currentPos.x < plateau_length &&  // rând < length
            currentPos.y >= 0 && currentPos.y < plateau_width) {    // coloană < width

            TerrainTile nextTile{};
            nextTile.position = currentPos;  // (rând, coloană)

            // ACCES CORECT: game_matrix[rând][coloană] = [x][y]
            nextTile.type = game_matrix[f_to_i(currentPos.x)][f_to_i(currentPos.y)];

            rails.push_back(nextTile);
            }
    }

    if (!rails.empty()) {
        currentRailIndex = 0;
        currentGridPos = rails[currentRailIndex].position;
        nextGridPos = rails[currentRailIndex].position;

        const vec2 firstRailPos = rails[0].position;

        // Calculează poziția în world space (ACEEAȘI formulă ca în Update())
        CF xPos = (firstRailPos.y - plateau_width / 2.0f) * squareTileSize;
        CF zPos = (firstRailPos.x - plateau_length / 2.0f) * squareTileSize;

        // Setează Y puțin deasupra șinelor
        trainPosition = vec3(xPos, 0.5f, zPos);

        std::cout << "Train initialized at rail (" << firstRailPos.x << ", " << firstRailPos.y
                  << ") -> World: (" << xPos << ", " << zPos << ")" << std::endl;
    }
    resolution = window->GetResolution();
    textRenderer = new gfxc::TextRenderer(window->props.selfDir, resolution.x, resolution.y);
    textRenderer->Load("assets/fonts/Hack-Bold.ttf", 24);

    railGrid.assign(plateau_length, vector(plateau_width, false));
    for (const auto &[type, position] : rails) {
        CI rr = f_to_i(position.x); // rând
        CI cc = f_to_i(position.y); // coloană
        if (rr >= 0 && rr < plateau_length && cc >= 0 && cc < plateau_width) {
            railGrid[rr][cc] = true;
        }
    }

    // Initialize train movement state
    tileProgress = 0.0f;
    trainSpeed = 19.0f; // ajustează după preferință
    autoMove = true;   // pornește automat; setează false dacă vrei manual start
}

Tema2::~Tema2()
{
    for (int i = 0; i < plateau_length; i++)
        free(game_matrix[i]);
    free(game_matrix);
}

bool Tema2::IsIntersectionAt(CI row, CI col) const {
    if (row < 0 || row >= plateau_length || col < 0 || col >= plateau_width) return false;

    // Numărăm vecinii (4-directii)
    constexpr pair<int, int> dirs[4] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    int count = 0;
    for (const auto&[fst, snd] : dirs) {
        CI nr = row + fst, nc = col + snd;
        if (nr >= 0 && nr < plateau_length && nc >= 0 && nc < plateau_width) {
            if (railGrid[nr][nc]) ++count;
        }
    }
    // Dacă există cel puțin 3 vecini în total => e intersecție (înseamnă cel puțin 2 ieșiri
    // în afara direcției din care a venit; vezi comentariul tău)
    return count >= 3;
}

// Convertește o poziție de tile (rând, col) la poziție world (x, y, z)
// y default = 0.5 (deasupra șinelor) — păstrează aceeași formulă folosită în cod
vec3 Tema2::WorldPosFromTile(CV2 &tilePos, CF y) {
    CF xPos = (tilePos.y - plateau_width / 2.0f) * squareTileSize;   // col -> X
    CF zPos = (tilePos.x - plateau_length / 2.0f) * squareTileSize;  // row -> Z
    return {xPos, y, zPos};
}
// Exemplu de implementare pentru Tema2::UpdateAutoMove
// Înlocuiește sau adaptează la funcția ta existentă UpdateAutoMove(deltaTimeSeconds).
void Tema2::UpdateAutoMove(CF deltaTimeSeconds)
{
    if (!autoMove) return;
    if (rails.empty()) {
        autoMove = false;
        return;
    }

    // Asigurăm index valid
    if (currentRailIndex < 0) currentRailIndex = 0;
    if (currentRailIndex >= static_cast<int>(rails.size())) currentRailIndex = static_cast<int>(rails.size()) - 1;

    CI nextIndex = currentRailIndex + autoMoveDirection;
    // dacă nu mai avem vecin în direcția aleasă, oprim mișcarea
    if (nextIndex < 0 || nextIndex >= static_cast<int>(rails.size())) {
        autoMove = false;
        return;
    }

    CV3 curPos = WorldPosFromTile(rails[currentRailIndex].position, 0.5f);
    CV3 nextPos = WorldPosFromTile(rails[nextIndex].position, 0.5f);

    const vec3 delta = nextPos - curPos;
    float dist = length(delta);
    if (dist < 1e-6f) dist = 1.0f; // evităm diviziunea la zero

    const vec3 dir = normalize(delta);

    // calculăm yaw astfel încât trenul să se alinieze la direcția mișcării
    targetYaw = atan2(dir.x, dir.z) + RADIANS(90.0f);
    trainYaw = targetYaw;
    prevYaw = trainYaw;

    // actualizăm progresul pe segment (0.0 -> 1.0)
    tileProgress += (deltaTimeSeconds * trainSpeed) / dist;

    // clamp și actualizează poziția trenului (interp între cur și next)
    CF prog = glm::clamp(tileProgress, 0.0f, 1.0f);
    trainPosition = mix(curPos, nextPos, prog);

    if (tileProgress >= 1.0f) {
        ivec2 oldRailPos = rails[currentRailIndex].position; // Reținem poziția veche

        // Trecem la următorul nod
        currentRailIndex = nextIndex;
        tileProgress = 0.0f; // Resetăm progresul pentru noul segment

        // Actualizăm coordonatele grid
        currentGridPos = rails[currentRailIndex].position;
        // trainX = currentGridPos.x;
        // trainY = currentGridPos.y;

        // Verificăm numărul de vecini pentru a detecta intersecțiile
        CI vecini = getNeighs(railGrid, rails[currentRailIndex], plateau_length, plateau_width);
        cout << "vecini: " << vecini << '\n';

        if (vecini > 2) {
            // Suntem într-o intersecție - oprim mișcarea automată
            autoMove = false;
            return;
        }

        // Căutăm următorul tile valid (evitând să ne întoarcem)
        bool foundNext = false;

        // Direcții posibile: sus, jos, stânga, dreapta
        const ivec2 dirs[] = {{0, 1}, {0, -1}, {-1, 0}, {1, 0}};

        for (const auto& dir : dirs) {
            ivec2 potentialNext = currentGridPos + dir;

            // Verificăm dacă este valid și nu este tile-ul de unde venim
            if (potentialNext.x >= 0 && potentialNext.x < plateau_length &&
                potentialNext.y >= 0 && potentialNext.y < plateau_width &&
                railGrid[potentialNext.x][potentialNext.y] &&
                potentialNext != oldRailPos) {

                // Găsim indexul acestui tile în vectorul rails
                for (int i = 0; i < static_cast<int>(rails.size()); i++) {
                    if (rails[i].position == potentialNext) {
                        // Determinăm direcția (înainte sau înapoi în vector)
                        autoMoveDirection = (i > currentRailIndex) ? 1 : -1;
                        nextGridPos = potentialNext;
                        foundNext = true;
                        break;
                    }
                }
                if (foundNext) break;
            }
        }

        if (!foundNext) {
            // Nu am găsit continuare validă
            autoMove = false;
        }
    }
}
void Tema2::Init()
{
    zFar = 2000.0f;

    constexpr float centerX = plateau_width * squareTileSize * 0.5f;
    constexpr float centerZ = plateau_length * squareTileSize * 0.5f;

    // Cameră de sus, privind în jos
    minimapCamera->Set(
        vec3(centerX, 60.0f, centerZ),   // poziție sus
        vec3(centerX, 0.0f, centerZ),    // target
        vec3(0, 0, -1)                   // up (important!)
    );
    camera->Set(vec3(12, 20, 15), vec3(0, 14, 2), vec3(0, 11, 0));

    {
        const auto mesh = new Mesh("box");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        const auto mesh = new Mesh("sphere");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }
    {
        const auto shader = new Shader("TrainShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // Minimap
        {
        const vector vertices = {
            VertexFormat(vec3(0, 0, 0), PLAIN_GREEN),
            VertexFormat(vec3(1, 0, 0), PLAIN_GREEN),
            VertexFormat(vec3(1, 1, 0), PLAIN_GREEN),
            VertexFormat(vec3(0, 1, 0), PLAIN_GREEN)
        };
        const vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
        meshes["terrain_plain"] = new Mesh("terrain_plain");
        meshes["terrain_plain"]->InitFromData(vertices, indices);
    }

    {
        const vector vertices = {
            VertexFormat(vec3(0, 0, 0), WATER_BLUE),
            VertexFormat(vec3(1, 0, 0), WATER_BLUE),
            VertexFormat(vec3(1, 1, 0), WATER_BLUE),
            VertexFormat(vec3(0, 1, 0), WATER_BLUE)
        };
        const vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
        meshes["terrain_water"] = new Mesh("terrain_water");
        meshes["terrain_water"]->InitFromData(vertices, indices);
    }

    {
        const vector vertices = {
            VertexFormat(vec3(0, 0, 0), MOUNTAIN_BROWN),
            VertexFormat(vec3(1, 0, 0), MOUNTAIN_BROWN),
            VertexFormat(vec3(1, 1, 0), MOUNTAIN_BROWN),
            VertexFormat(vec3(0, 1, 0), MOUNTAIN_BROWN)
        };
        vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
        meshes["terrain_mountain"] = new Mesh("terrain_mountain");
        meshes["terrain_mountain"]->InitFromData(vertices, indices);
    }

    {
        const vector vertices = {
            VertexFormat(vec3(0, 0, 0), vec3(0.2f)),
            VertexFormat(vec3(1, 0, 0), vec3(0.2f)),
            VertexFormat(vec3(1, 1, 0), vec3(0.2f)),
            VertexFormat(vec3(0, 1, 0), vec3(0.2f))
        };
        vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};
        meshes["rail_plain"] = new Mesh("rail_plain");
        meshes["rail_plain"]->InitFromData(vertices, indices);
    }

    {
        const vector vertices = {
            VertexFormat(vec3(0, 0.5f, 0), RED),    // Varf sageata
            VertexFormat(vec3(-0.3f, -0.5f, 0), RED), // Stanga
            VertexFormat(vec3(0.3f, -0.5f, 0), RED)   // Dreapta
        };
        const vector<unsigned int> indices = {0, 1, 2};
        meshes["arrow_train"] = new Mesh("arrow_train");
        meshes["arrow_train"]->InitFromData(vertices, indices);
    }

    {
        const vector vertices = {
            VertexFormat(vec3(0, 0, 0), vec3(1, 1, 1)),
            VertexFormat(vec3(1, 0, 0), vec3(1, 1, 1)),
            VertexFormat(vec3(1, 1, 0), vec3(1, 1, 1)),
            VertexFormat(vec3(0, 1, 0), vec3(1, 1, 1))
        };
        const vector<unsigned int> indices = {0, 1, 1, 2, 2, 3, 3, 0};
        meshes["minimap_border"] = new Mesh("minimap_border");
        meshes["minimap_border"]->SetDrawMode(GL_LINES);
        meshes["minimap_border"]->InitFromData(vertices, indices);
    }
    constexpr auto ORIGIN = vec3(0, 0, 0);
    AddMeshToList(CreateRectangle("resource_bar_filled_grains", ORIGIN,
            GRAIN_COLOR, 20, 40, true));
    AddMeshToList(CreateRectangle("resource_bar_filled_rock", ORIGIN,
            STONE_COLOR, 20, 40, true));
    AddMeshToList(CreateRectangle("resource_bar_filled_wood", ORIGIN,
            WOOD_COLOR, 20, 40, true));

    AddMeshToList(CreateRectangle("resource_bar_empty", ORIGIN,
            DARK_GRAY, 20, 40, false));
        // Parametri border
    constexpr float borderRadius = 0.06f;      // colțuri rotunjite (0..0.5)
    constexpr int segmentsPerCorner = 16;      // cât de rotund se vede colțul

    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Funcție lambda pentru a adăuga un vertex (x,y) în planul 0..1
    auto pushVertex = [&](CF x, CF y) {
        vertices.emplace_back(vec3(x, y, 0.0f), vec3(0.0f)); // culoare inițială (negru), sau alocă vec3(1) dacă shader folosește uniform
    };

    // Colțuri (center) în coordonate normalizate
    constexpr float r = glm::clamp(borderRadius, 0.0f, 0.49f);
    constexpr float x0 = 0.0f + r;
    constexpr float x1 = 1.0f - r;
    constexpr float y0 = 0.0f + r;
    constexpr float y1 = 1.0f - r;

    // Unghiuri pentru colțuri (în ordine: bottom-right, top-right, top-left, bottom-left)
    constexpr auto PI = glm::pi<float>();
    struct Corner { vec2 center; float startAngle; float endAngle; };
    array corners = {
        Corner{ vec2(x1, y0), -PI/2.0f, 0.0f },      // bottom-right
        Corner{ vec2(x1, y1), 0.0f, PI/2.0f },       // top-right
        Corner{ vec2(x0, y1), PI/2.0f, PI },         // top-left
        Corner{ vec2(x0, y0), PI, 3.0f*PI/2.0f }     // bottom-left
    };

    for (int ci = 0; ci < 4; ++ci) {
        const auto &[center, startAngle, endAngle] = corners[ci];
        for (int s = 0; s <= segmentsPerCorner; ++s) {
            float t = i_to_f(s) / i_to_f(segmentsPerCorner);
            float angle = mix(startAngle, endAngle, t);
            float vx = center.x + r * cos(angle);
            float vy = center.y + r * sin(angle);
            pushVertex(vx, vy);
        }
    }

    // Indici consecutivi pentru GL_LINE_LOOP
    const auto vertCount = static_cast<unsigned int>(vertices.size());
    indices.reserve(vertCount);
    for (unsigned int i = 0; i < vertCount; ++i) indices.push_back(i);

    // Creează mesh-ul și setează draw mode GL_LINE_LOOP
    meshes["minimap_border"] = new Mesh("minimap_border");
    meshes["minimap_border"]->SetDrawMode(GL_LINE_LOOP);
    meshes["minimap_border"]->InitFromData(vertices, indices);
}

void Tema2::FrameStart()
{
    glClearColor(0.4f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}
void Tema2::RenderColorfulHouse(CV3& position, CV3& wallColor, CF scale)
{
    // Pereți colorați
    {
        this->activeColor = wallColor;
        mat4 modelMatrix = translate(mat4(1), position);
        modelMatrix = translate(modelMatrix, vec3(0, 0.8f * scale, 0));
        modelMatrix = glm::scale(modelMatrix, vec3(2.5f * scale, 1.6f * scale, 2.5f * scale));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }

    // Acoperiș roșu
    {
        this->activeColor = vec3(0.8f, 0.2f, 0.2f);
        mat4 modelMatrix = translate(mat4(1), position);
        modelMatrix = translate(modelMatrix, vec3(0, 2.0f * scale, 0));
        modelMatrix = glm::scale(modelMatrix, vec3(2.8f * scale, 0.6f * scale, 2.8f * scale));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }

    // Ușă și ferestre simple
    {
        this->activeColor = vec3(0.3f, 0.2f, 0.1f);
        mat4 modelMatrix = translate(mat4(1), position);
        modelMatrix = translate(modelMatrix, vec3(0, 0.6f * scale, 1.26f * scale));
        modelMatrix = glm::scale(modelMatrix, vec3(0.5f * scale, 1.0f * scale, 0.05f * scale));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
}
void Tema2::Update(float deltaTimeSeconds)
{
    UpdateAutoMove(deltaTimeSeconds);

    elapsedTimeGame += deltaTimeSeconds;
    RenderColorfulHouse(vec3(-20, 0, -20), vec3(0.9f, 0.8f, 0.6f), 1.0f);
    RenderColorfulHouse(vec3(20, 0, -20), vec3(0.9f, 0.8f, 0.6f), 1.2f);
    RenderColorfulHouse(vec3(0, 0, 30), vec3(0.9f, 0.8f, 0.6f), 0.8f);

    // ============================ 1. TERRAIN ============================
    for (int i = 0; i < plateau_width; i++) {      // i = width (coloană)
        for (int j = 0; j < plateau_length; j++) { // j = length (rând)

            if (river(i, j) or stream1(i, j) or stream2(i, j))
                this->activeColor = WATER_BLUE;
            else if (munte1(i, j) or munte2(i, j) or munte3(i, j))
                this->activeColor = MOUNTAIN_BROWN;
            else
                this->activeColor = PLAIN_GREEN;

            // i = coloană (width) → axa X
            // j = rând (length) → axa Z
            CF xPos = (i_to_f(i) - plateau_width / 2.0f) * squareTileSize;
            CF zPos = (i_to_f(j) - plateau_length / 2.0f) * squareTileSize;

            auto modelMatrix = mat4(1);
            modelMatrix = translate(modelMatrix, vec3(xPos, -0.2f, zPos));
            modelMatrix = scale(modelMatrix, vec3(squareTileSize, 0.6f, squareTileSize));
            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
    }

    // ============================ 2. RAILS ============================
    for (const auto& [type, position] : rails) {

        CF xPos = (position.y - plateau_width / 2.0f) * squareTileSize;   // coloana -> X
        CF zPos = (position.x - plateau_length / 2.0f) * squareTileSize;  // rand -> Z

        if (type == PLAIN)
            this->activeColor = vec3(0.2f);
        else if (type == STREAM)
            this->activeColor = vec3(0.5f);
        else if (type == MOUNTAIN)
            this->activeColor = vec3(0.1f);

        auto modelMatrix = translate(mat4(1), vec3(xPos, 0.41f, zPos));  // Deasupra terenului
        modelMatrix = scale(modelMatrix, vec3(squareTileSize * 0.85f, 0.05f, squareTileSize * 0.85f));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
    // ============================ 3. TRAIN ============================
    {
        CF trainFlip = RADIANS(180.0f);
        // ================================== 1. YELLOW DECK ==================================
        {
            this->activeColor = YELLOW;
            mat4 modelMatrix = translate(mat4(1), trainPosition);
            modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

            modelMatrix = translate(modelMatrix, vec3(0, 0.6f, 0));
            modelMatrix = scale(modelMatrix, vec3(4.0f, 0.2f, 1.5f));
            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
        // ================================== 2. GREEN CABIN ==================================
        {
            this->activeColor = GREEN;
            mat4 modelMatrix = translate(mat4(1), trainPosition);
            modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

            modelMatrix = translate(modelMatrix, vec3(-1.25f, 1.45f, 0));
            modelMatrix = scale(modelMatrix, vec3(1.5f, 1.5f, 1.5f));
            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
        // =================================== 3. BLUE BODY ===================================
        {
            this->activeColor = BLUE;
            mat4 modelMatrix = translate(mat4(1), trainPosition);
            modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

            modelMatrix = translate(modelMatrix, vec3(0.75f, 1.1f, 0));
            modelMatrix = scale(modelMatrix, vec3(2.5f, 0.8f, 1.2f));
            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
        // ================================ 4. PINK CONNECTOR =================================
        {
            this->activeColor = PINK;
            mat4 modelMatrix = translate(mat4(1), trainPosition);
            modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

            modelMatrix = translate(modelMatrix, vec3(2.05f, 1.1f, 0));
            modelMatrix = scale(modelMatrix, vec3(0.2f, 0.2f, 0.2f));
            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
        // ================================== 5. RED WHEELS ===================================
        {
            this->activeColor = RED;
            for (int i = 0; i < 6; i++) {
                CF xPos = -1.6f + i_to_f(i) * 0.65f;

                // Left sidew wheels
                {
                    mat4 modelMatrix = translate(mat4(1), trainPosition);
                    modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

                    modelMatrix = translate(modelMatrix, vec3(xPos, 0.35f, 0.6f));
                    modelMatrix = scale(modelMatrix, vec3(0.5f, 0.5f, 0.2f));
                    RenderMesh(meshes["sphere"], shaders["TrainShader"], modelMatrix);
                }

                // Right side wheels
                {
                    mat4 modelMatrix = translate(mat4(1), trainPosition);
                    modelMatrix = rotate(modelMatrix, trainYaw + trainFlip, vec3(0, 1, 0));

                    modelMatrix = translate(modelMatrix, vec3(xPos, 0.35f, -0.6f));
                    modelMatrix = scale(modelMatrix, vec3(0.5f, 0.5f, 0.2f));
                    RenderMesh(meshes["sphere"], shaders["TrainShader"], modelMatrix);
                }
            }
        }
    }
    // Render target camera (dacă este activat)
    if (renderCameraTarget)
    {
        mat4 modelMatrix = translate(mat4(1), camera->GetTargetPosition());
        modelMatrix = scale(modelMatrix, vec3(0.1f));
        RenderMesh(meshes["sphere"], shaders["VertexNormal"], modelMatrix);
    }

    {
        CI totalSeconds = d_to_i(elapsedTimeGame), minutes = totalSeconds / 60, seconds = totalSeconds % 60;
        stringstream ss1, ss2, ss3;
        ss1 << setfill('0') << setw(2) << minutes << ":" << setfill('0') << setw(2) << seconds;

        glDisable(GL_DEPTH_TEST);
        textRenderer->RenderText(ss1.str(), i_to_f(resolution.x) - 100.0f, 20.0f, 1.0f, BLACK);

        ss2 << fixed << setprecision(1);
        ss2 << setfill('0') << setw(5) << score;
        textRenderer->RenderText(ss2.str(), 20.0f, 15.0f, 1.0f, BLACK);

        ss3 << "Level: " << level;
        textRenderer->RenderText(ss3.str(), 20.0f, 35.0f, 1.0f, BLACK);
        glEnable(GL_DEPTH_TEST);
    }

    static bool debugOnce = false;
    if (!debugOnce) {
        debugOnce = true;

        // Teren la (10, 10)
        int i = 10, j = 10;
        CF xPos_terrain = (i_to_f(i) - plateau_width / 2.0f) * squareTileSize;
        CF zPos_terrain = (i_to_f(j) - plateau_length / 2.0f) * squareTileSize;
        std::cout << "Terrain (10, 10): X=" << xPos_terrain << ", Z=" << zPos_terrain << std::endl;

        // Prima șină (care ar trebui să fie undeva prin (10, 10))
        if (!rails.empty()) {
            currentRailIndex = 0;
            prevYaw = 0.0f;
            if (rails.size() > 1) {
                vec3 cur = WorldPosFromTile(rails[0].position, 0.5f);
                vec3 next = WorldPosFromTile(rails[1].position, 0.5f);
                vec3 d = next - cur;
                if (length(d) > 1e-6f) d = normalize(d);
                else d = vec3(0.0f, 0.0f, -1.0f);
                targetYaw = atan2(d.x, d.z) + RADIANS(90.0f);
                // setăm trainYaw la target sau la prev în funcție de cum vrei să pornească
                trainYaw = targetYaw;
                prevYaw = trainYaw;
            }
        }
    }

    // {// 6. Render Minimap (Adjusted for xOffset)
    glDisable(GL_DEPTH_TEST);
    RenderMinimap();
    glEnable(GL_DEPTH_TEST);


}
using namespace transform2D;
void Tema2::RenderMinimap()
{
    constexpr int minimapSize = 170;
    constexpr int padding = 20;

    // Mut minimap-ul în coltul stânga-jos
    constexpr int viewportX = padding;
    constexpr int viewportY = padding;

    // Setăm viewport-ul pentru minimap (pătrat)
    glDisable(GL_DEPTH_TEST);
    glViewport(viewportX, viewportY, minimapSize, minimapSize);

    // ---------- PROIECȚIE ORTOGONALĂ CU ZOOM FIX ----------
    // Ajustează minimapWorldSize pentru nivelul de zoom dorit (mai mic = zoom in)
    constexpr float minimapWorldSize = 30.0f;
    // Folosesc un factor pentru a mări puțin aria (poți ajusta după preferință)
    constexpr float halfExtent = minimapWorldSize * 2.2f;
    constexpr float nearPlane = 0.9f;
    constexpr float farPlane  = 200.0f;

    const auto minimapProjection = ortho(
        -halfExtent, halfExtent,
        -halfExtent, halfExtent,
        nearPlane, farPlane
    );

    // ---------- VIEW: CAMERA TOP‑DOWN (centrare pe tren) ----------
    const auto center = vec3(trainPosition.x, 0.0f, trainPosition.z);
    constexpr float cameraHeight = 70.0f; // înălțimea camerei deasupra terenului
    const auto eye    = vec3(center.x, cameraHeight, center.z);
    const auto target = vec3(center.x, 0.0f, center.z);
    constexpr auto up = vec3(0.0f, 0.0f, -1.0f);

    implemented::Camera* oldCamera = camera;
    const mat4 oldProjection = projectionMatrix;

    // Actualizăm minimapCamera
    minimapCamera->Set(eye, target, up);

    // Swap globals → RenderMesh va folosi acum view/projection de la minimap
    camera = minimapCamera;
    projectionMatrix = minimapProjection;

    // ---------- RENDER TEREN, SINE, TREN folosind RenderMesh neschimbat ----------
    Shader* shader = shaders["TrainShader"];
    shader->Use();

    // TEREN
    for (int i = 0; i < plateau_width; i++) {
        for (int j = 0; j < plateau_length; j++) {

            if (river(i, j) || stream1(i, j) || stream2(i, j))
                activeColor = WATER_BLUE;
            else if (munte1(i, j) || munte2(i, j) || munte3(i, j))
                activeColor = MOUNTAIN_BROWN;
            else
                activeColor = PLAIN_GREEN;

            CF x = (i_to_f(i) - plateau_width  / 2.0f) * squareTileSize;
            CF z = (i_to_f(j) - plateau_length / 2.0f) * squareTileSize;

            auto model = mat4(1);
            model = translate(model, vec3(x, 0, z));
            model = scale(model, vec3(squareTileSize, 0.1f, squareTileSize));

            // apel normal, prototipul RENDER MESH rămâne neschimbat
            RenderMesh(meshes["box"], shader, model);
        }
    }

    // SINE
    for (const auto& [type, position] : rails) {
        if (type == PLAIN)
            activeColor = vec3(0.2f);
        else if (type == STREAM)
            activeColor = vec3(0.5f);
        else
            activeColor = vec3(0.1f);

        CF x = (position.y - plateau_width  / 2.0f) * squareTileSize;
        CF z = (position.x - plateau_length / 2.0f) * squareTileSize;

        auto model = mat4(1);
        model = translate(model, vec3(x, 0.2f, z));
        model = scale(model, vec3(squareTileSize * 0.8f, 0.2f, squareTileSize * 0.8f));

        RenderMesh(meshes["box"], shader, model);
    }

    // TREN
    {
        activeColor = vec3(1, 0, 0);
        auto model = mat4(1);
        model = translate(model, trainPosition + vec3(0, 0.4f, 0));
        model = scale(model, vec3(1.2f, 0.4f, 1.2f));

        RenderMesh(meshes["box"], shader, model);
    }

    // ---------- DESENARE BORDER NEGRU SUBȚIRE ----------
    // Construim un model pentru mesh-ul "minimap_border" astfel încât
    // vârfurile (0..1,0..1) ale mesh-ului să acopere exact [-halfExtent, +halfExtent] pe X și Z.
    // Procedură: scalăm (2*halfExtent), rotim -90° pe X (pentru a mapa Y->Z), apoi translatăm la -halfExtent.
    auto borderModel = mat4(1);
    borderModel = translate(borderModel, vec3(-halfExtent, 0.0f, -halfExtent));
    borderModel = rotate(borderModel, RADIANS(-90.0f), vec3(1.0f, 0.0f, 0.0f));
    borderModel = scale(borderModel, vec3(2.0f * halfExtent, 1.0f, 2.0f * halfExtent));

    // setează culoarea la negru și grosime linie subțire
    activeColor = vec3(0.0f, 0.0f, 0.0f);
    glLineWidth(1.0f);
    // folosește mesh-ul de border (setat cu GL_LINES)
    RenderMesh(meshes["minimap_border"], shader, borderModel);
    // (opțional) dacă vrei să restaurezi line width la o valoare implicită, poți face glLineWidth(1.0f) după restore

    // Restaurăm globalele inițiale
    camera = oldCamera;
    projectionMatrix = oldProjection;

    // ---------- RESTABILIRE VIEWPORT ----------
    glViewport(0, 0, resolution.x, resolution.y);
    glEnable(GL_DEPTH_TEST);
}
/*
auto resourceBarMat = mat3(1) * Translate(150, 10);
for (int i = 0; i < 5; ++i) {
if (i < res.size()) {
if (res[i] == WOOD) {
RenderMesh(meshes["resource_bar_filled_wood"], shaders["VertexColor"], resourceBarMat);
} else if (res[i] == GRAINS) {
RenderMesh(meshes["resource_bar_filled_grains"], shaders["VertexColor"], resourceBarMat);
} else if (res[i] == ROCK) {
RenderMesh(meshes["resource_bar_filled_rock"], shaders["VertexColor"], resourceBarMat);
}
}
else
RenderMesh(meshes["resource_bar_empty"], shaders["VertexColor"],resourceBarMat);
resourceBarMat *= Translate(30, 0);
}*/
void Tema2::FrameEnd()
{
    // DrawCoordinateSystem(camera->GetViewMatrix(), projectionMatrix);
}

void Tema2::RenderMesh(Mesh * mesh, Shader * shader, const mat4 & modelMatrix)
{
    if (!mesh || !shader || !shader->program)
        return;

    shader->Use();
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    CI loc_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3fv(loc_color, 1, value_ptr(this->activeColor));

    mesh->Render();
}

void Tema2::OnInputUpdate(CF deltaTime, int mods)
{

    cout << "autoMove: " << autoMove << endl;

    if (!autoMove) {
        direction = ivec2(0, 0);

        if (window->KeyHold(GLFW_KEY_W))        direction.y = 1;
        else if (window->KeyHold(GLFW_KEY_S))   direction.y = -1;
        else if (window->KeyHold(GLFW_KEY_A))   direction.x = -1;
        else if (window->KeyHold(GLFW_KEY_D))   direction.x = 1;

        if (direction != ivec2(0, 0)) {
            ivec2 target = currentGridPos + direction;

            // Verificăm dacă target-ul este valid
            if (target.x >= 0 && target.x < plateau_length &&
                target.y >= 0 && target.y < plateau_width &&
                railGrid[target.x][target.y]) {

                nextGridPos = target;

                // Găsim indexul în vectorul rails pentru poziția curentă și următoare
                int currentIdx = -1, nextIdx = -1;

                for (int i = 0; i < static_cast<int>(rails.size()); i++) {
                    if (rails[i].position == currentGridPos) currentIdx = i;
                    if (rails[i].position == nextGridPos) nextIdx = i;
                }

                if (currentIdx != -1 && nextIdx != -1) {
                    currentRailIndex = currentIdx;
                    autoMoveDirection = (nextIdx > currentIdx) ? 1 : -1;
                    tileProgress = 0.0f; // Resetăm progresul
                    autoMove = true;

                    cout << "Started moving from " << currentGridPos.x << "," << currentGridPos.y
                         << " to " << nextGridPos.x << "," << nextGridPos.y << endl;
                }
                }
        }
    }

    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        if (window->KeyHold(GLFW_KEY_W)) trainPosition.x -= trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_S)) trainPosition.x += trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_A)) trainPosition.z += trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_D)) trainPosition.z -= trainSpeed * deltaTime;
    }


    // Control FOV / Zoom
    if (isPerspective) {
        if (window->KeyHold(GLFW_KEY_I)) {
            fov += deltaTime * 20.0f;
            projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
        }
        if (window->KeyHold(GLFW_KEY_J)) {
            fov -= deltaTime * 20.0f;
            fov = glm::clamp(fov, 10.0f, 120.0f);
            projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
        }
    } else {
        if (window->KeyHold(GLFW_KEY_K)) {
            left -= 2.0f * deltaTime; right += 2.0f * deltaTime;
            bottom -= 2.0f * deltaTime; top += 2.0f * deltaTime;
            projectionMatrix = ortho(left, right, bottom, top, zNear, zFar);
        }
        if (window->KeyHold(GLFW_KEY_L)) {
            left += 2.0f * deltaTime; right -= 2.0f * deltaTime;
            bottom += 2.0f * deltaTime; top -= 2.0f * deltaTime;
            projectionMatrix = ortho(left, right, bottom, top, zNear, zFar);
        }
    }
}

// Modificare în Tema2::OnKeyPress
void Tema2::OnKeyPress(CI key, CI mods)
{
    if (key == GLFW_KEY_O) {
        isPerspective = false;
        projectionMatrix = ortho(left, right, bottom, top, zNear, zFar);
    }

    if (key == GLFW_KEY_P) {
        isPerspective = true;
        projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
    }

    if (key == GLFW_KEY_T) {
        renderCameraTarget = !renderCameraTarget;
    }
    if (key == GLFW_KEY_M) {
        // toggle auto movement
        autoMove = !autoMove;
        if (autoMove) {
            if (currentRailIndex < 0) currentRailIndex = 0;
            if (currentRailIndex >= static_cast<int>(rails.size())) currentRailIndex = static_cast<int>(rails.size()) - 1;
            tileProgress = 0.0f;
        }
    }

    // if (!autoMove) {
    //     if (key == GLFW_KEY_LEFT) {
    //         // TODO: caut in rails urmatoare pozitie in directia LEFT
    //         auto currentTile = rails[currentRailIndex];
    //         auto nextPos = find(rails, ??)
    //     }
    //     else if (key == GLFW_KEY_UP) {}
    //     else if (key == GLFW_KEY_RIGHT) {}
    //     else if (key == GLFW_KEY_DOWN) {}
    // }
}

void Tema2::OnKeyRelease(int key, int mods) {}

void Tema2::OnMouseMove(int mouseX, int mouseY, CI deltaX, CI deltaY)
{
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        constexpr float sensitivityOX = 0.001f;
        constexpr float sensitivityOY = 0.001f;

        if (window->GetSpecialKeyState() == 0) {
            renderCameraTarget = false;
            camera->RotateFirstPerson_OY(-i_to_f(deltaX) * sensitivityOY);
            camera->RotateFirstPerson_OX(-i_to_f(deltaY) * sensitivityOX);
        }
        if (window->GetSpecialKeyState() & GLFW_MOD_CONTROL) {
            renderCameraTarget = true;
            camera->RotateThirdPerson_OY(-i_to_f(deltaX) * sensitivityOY);
            camera->RotateThirdPerson_OX(-i_to_f(deltaY) * sensitivityOX);
        }
    }
}

void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height) {}