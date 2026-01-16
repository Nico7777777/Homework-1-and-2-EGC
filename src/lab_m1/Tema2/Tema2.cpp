#include "lab_m1/Tema2/Tema2.h"

#include <iostream>
#include <iomanip>
#include <ranges>

#include "lab_m1/lab5/lab_camera.h"
#include <vector>
#include <string>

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

        CF xPos = (firstRailPos.y - plateau_width / 2.0f) * squareTileSize;
        CF zPos = (firstRailPos.x - plateau_length / 2.0f) * squareTileSize;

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
    trainSpeed = 24.0f;
    autoMove = true;   // auto start
}
Tema2::~Tema2()
{
    for (int i = 0; i < plateau_length; i++)
        free(game_matrix[i]);
    free(game_matrix);
}

vec3 Tema2::WorldPosFromTile(CV2 &tilePos, CF y) {
    CF xPos = (tilePos.y - plateau_width / 2.0f) * squareTileSize;   // col -> X
    CF zPos = (tilePos.x - plateau_length / 2.0f) * squareTileSize;  // row -> Z
    return {xPos, y, zPos};
}
void Tema2::UpdateAutoMove(CF deltaTimeSeconds)
{
    if (!autoMove) return;
    if (rails.empty()) {
        autoMove = false;
        return;
    }

    // valid index
    if (currentRailIndex < 0) currentRailIndex = 0;
    if (currentRailIndex >= static_cast<int>(rails.size())) currentRailIndex = static_cast<int>(rails.size()) - 1;

    CI nextIndex = currentRailIndex + autoMoveDirection;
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

    targetYaw = atan2(dir.x, dir.z) + RADIANS(90.0f);
    trainYaw = targetYaw;
    prevYaw = trainYaw;

    tileProgress += (deltaTimeSeconds * trainSpeed) / dist;

    CF prog = glm::clamp(tileProgress, 0.0f, 1.0f);
    trainPosition = mix(curPos, nextPos, prog);

    if (tileProgress >= 1.0f) {
        const ivec2 oldRailPos = rails[currentRailIndex].position; // Reținem poziția veche

        currentRailIndex = nextIndex;
        tileProgress = 0.0f;

        currentGridPos = rails[currentRailIndex].position;
        // trainX = currentGridPos.x;
        // trainY = currentGridPos.y;

        CI vecini = getNeighs(railGrid, rails[currentRailIndex], plateau_length, plateau_width);
        // cout << "vecini: " << vecini << '\n';

        if (vecini > 2) {
            // Suntem într-o intersecție - oprim mișcarea automată
            autoMove = false;
            return;
        }

        // Căutăm următorul tile valid (evitând să ne întoarcem)
        bool foundNext = false;

        // Direcții posibile: sus, jos, stânga, dreapta

        for (const auto& d : dirs) {
            ivec2 potentialNext = currentGridPos + d;

            if (potentialNext.x >= 0 && potentialNext.x < plateau_length &&
                potentialNext.y >= 0 && potentialNext.y < plateau_width &&
                railGrid[potentialNext.x][potentialNext.y] &&
                potentialNext != oldRailPos) {

                for (int i = 0; i < static_cast<int>(rails.size()); i++) {
                    if (rails[i].position == potentialNext) {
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
            autoMove = false;
        }
    }
}
void Tema2::Init()
{
    InitStartButton();
    InitEndScreen();

    zFar = 2000.0f;
    constexpr float centerX = plateau_width * squareTileSize * 0.5f;
    constexpr float centerZ = plateau_length * squareTileSize * 0.5f;

    meshes["rail_cylinder"] = CreateCylinderMesh("rail_cylinder", 0.06f * squareTileSize, 0.9f * squareTileSize, 20, vec3(0.2f));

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
    constexpr float borderRadius = 0.06f;      // rounded corners (0..0.5)
    constexpr int segmentsPerCorner = 16;      // radius

    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    auto pushVertex = [&](CF x, CF y) {
        vertices.emplace_back(vec3(x, y, 0.0f), vec3(0.0f));
    };

    constexpr float r = glm::clamp(borderRadius, 0.0f, 0.49f);
    constexpr float x0 = 0.0f + r;
    constexpr float x1 = 1.0f - r;
    constexpr float y0 = 0.0f + r;
    constexpr float y1 = 1.0f - r;

    // Corners: bottom-right, top-right, top-left, bottom-left)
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

    meshes["minimap_border"] = new Mesh("minimap_border");
    meshes["minimap_border"]->SetDrawMode(GL_LINE_LOOP);
    meshes["minimap_border"]->InitFromData(vertices, indices);

    {
        vertices = {
            VertexFormat(vec3(0.0f, 0.0f, 0.0f), vec3(0, 0, 1)),  // bottom-left
            VertexFormat(vec3(1.0f, 0.0f, 0.0f), vec3(0, 0, 1)),  // bottom-right
            VertexFormat(vec3(1.0f, 1.0f, 0.0f), vec3(0, 0, 1)),  // top-right
            VertexFormat(vec3(0.0f, 1.0f, 0.0f), vec3(0, 0, 1))   // top-left
        };

        indices = {
            0, 1, 2,  // first triangle
            0, 2, 3   // second triangle
        };

        meshes["screen_quad"] = new Mesh("screen_quad");
        meshes["screen_quad"]->InitFromData(vertices, indices);
    }
    AddMeshToList(CreateRectangle("resourceBarUnfilled", ORIGIN, RED, 1.0f, 1.0f, false));
    AddMeshToList(CreateRectangle("resourceBarGrain", ORIGIN, GRAIN_COLOR, 1.0f, 1.0f, true));
    AddMeshToList(CreateRectangle("resourceBarStone", ORIGIN, STONE_COLOR, 1.0f, 1.0f, true));
    AddMeshToList(CreateRectangle("resourceBarWood", ORIGIN, WOOD_COLOR, 1.0f, 1.0f, true));
}

void Tema2::FrameStart()
{
    glClearColor(0.4f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}
void Tema2::RenderScreenRectangle(const vec2& position, const vec2& size, const vec3& color, const bool filled=false)
{
    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);
    CI screenWidth = viewport[2];
    CI screenHeight = viewport[3];

    // ortho 2D proj mat
    mat4 orthoMatrix = ortho(
        0.0f, static_cast<float>(screenWidth),
        0.0f, static_cast<float>(screenHeight),
        -1.0f, 1.0f
    );

    auto modelMatrix = mat4(1.0f);
    modelMatrix = translate(modelMatrix, vec3(position.x, position.y, 0.0f));
    modelMatrix = scale(modelMatrix, vec3(size.x, size.y, 1.0f));

    // Folosim shader-ul VertexColor (cel folosit de ob2D)
    const Shader* shader = shaders["VertexColor"];
    if (!shader) {
        cout << "ERROR: VertexColor shader not found!" << endl;
        return;
    }

    shader->Use();

    const GLint loc_model = glGetUniformLocation(shader->program, "Model");
    const GLint loc_view = glGetUniformLocation(shader->program, "View");
    const GLint loc_projection = glGetUniformLocation(shader->program, "Projection");
    auto viewMatrix = mat4(1.0f);
    if (loc_model != -1) {
        glUniformMatrix4fv(loc_model, 1, GL_FALSE, value_ptr(modelMatrix));
    }
    if (loc_view != -1) {
        glUniformMatrix4fv(loc_view, 1, GL_FALSE, value_ptr(viewMatrix));
    }
    if (loc_projection != -1) {
        glUniformMatrix4fv(loc_projection, 1, GL_FALSE, value_ptr(orthoMatrix));
    }

    if (!filled)
        meshes["resourceBarUnfilled"]->Render();
    else {
        if (color == GRAIN_COLOR)
            meshes["resourceBarGrain"]->Render();
        else if (color == STONE_COLOR)
            meshes["resourceBarStone"]->Render();
        else if (color == WOOD_COLOR)
            meshes["resourceBarWood"]->Render();
    }
}
void Tema2::RenderPrincipalStation(CV3& position, CV3& wallColor, CV3& color, CF scale)
{
    // Main body (walls)
    {
        this->activeColor = wallColor;
        mat4 model = translate(mat4(1), position);
        model = translate(model, vec3(0.0f, 0.9f * scale, 0.0f)); // ridicăm pe Y jumătate din înălțime
        model = glm::scale(model, vec3(2.6f * scale, 1.8f * scale, 2.2f * scale));
        model = rotate(model, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], model);
    }

    // Roof - two slanted halves to create a pitched roof
    {
        this->activeColor = color * 0.9f; // un pic mai închis
        // Left half
        mat4 leftRoof = translate(mat4(1), position);
        leftRoof = translate(leftRoof, vec3(-0.05f * scale, 2.05f * scale, 0.0f));
        leftRoof = rotate(leftRoof, RADIANS(20.0f), vec3(0, 0, 1)); // înclinare
        leftRoof = glm::scale(leftRoof, vec3(2.9f * scale, 0.5f * scale, 2.4f * scale));
        leftRoof = rotate(leftRoof, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], leftRoof);

        // Right half
        mat4 rightRoof = translate(mat4(1), position);
        rightRoof = translate(rightRoof, vec3(0.05f * scale, 2.05f * scale, 0.0f));
        rightRoof = rotate(rightRoof, RADIANS(-20.0f), vec3(0, 0, 1)); // înclinare opusă
        rightRoof = glm::scale(rightRoof, vec3(2.9f * scale, 0.5f * scale, 2.4f * scale));
        rightRoof = rotate(rightRoof, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], rightRoof);
    }

    // Chimney
    {
        this->activeColor = vec3(0.3f, 0.15f, 0.1f);
        mat4 chim = translate(mat4(1), position);
        chim = translate(chim, vec3(0.8f * scale, 2.6f * scale, 0.6f * scale));
        chim = glm::scale(chim, vec3(0.25f * scale, 0.8f * scale, 0.25f * scale));
        chim = rotate(chim, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], chim);
    }

    // Front door (with frame and knob)
    {
        // Frame (darker)
        this->activeColor = vec3(0.15f, 0.10f, 0.07f);
        mat4 frame = translate(mat4(1), position);
        frame = translate(frame, vec3(0.0f, 0.55f * scale, 1.11f * scale));
        frame = glm::scale(frame, vec3(0.65f * scale, 1.0f * scale, 0.08f * scale));
        frame = rotate(frame, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], frame);

        // Door panel (slightly lighter)
        this->activeColor = vec3(0.45f, 0.25f, 0.12f);
        mat4 door = translate(mat4(1), position);
        door = translate(door, vec3(0.0f, 0.55f * scale, 1.14f * scale));
        door = glm::scale(door, vec3(0.4f * scale, 0.85f * scale, 0.03f * scale));
        door = rotate(door, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], door);

        // Door knob
        this->activeColor = vec3(0.9f, 0.75f, 0.2f);
        mat4 knob = translate(mat4(1), position);
        knob = translate(knob, vec3(0.17f * scale, 0.55f * scale, 1.17f * scale));
        knob = glm::scale(knob, vec3(0.05f * scale));
        knob = rotate(knob, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["sphere"], shaders["TrainShader"], knob);
    }

    // Windows: two front windows with frame + glass
    for (int side = -1; side <= 1; side += 2) {
        // Frame
        this->activeColor = vec3(0.12f, 0.08f, 0.06f);
        mat4 frame = translate(mat4(1), position);
        frame = translate(frame, vec3(side * 0.95f * scale, 1.0f * scale, 1.12f * scale));
        frame = glm::scale(frame, vec3(0.6f * scale, 0.6f * scale, 0.06f * scale));
        frame = rotate(frame, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], frame);

        // Glass (slightly bluish)
        this->activeColor = vec3(0.55f, 0.75f, 0.95f) * 0.9f;
        mat4 glass = translate(mat4(1), position);
        glass = translate(glass, vec3(side * 0.95f * scale, 1.0f * scale, 1.135f * scale));
        glass = glm::scale(glass, vec3(0.5f * scale, 0.5f * scale, 0.02f * scale));
        glass = rotate(glass, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], glass);

        // Window cross (two thin bars)
        this->activeColor = vec3(0.2f, 0.12f, 0.08f);
        mat4 barH = translate(mat4(1), position);
        barH = translate(barH, vec3(side * 0.95f * scale, 1.0f * scale, 1.14f * scale));
        barH = glm::scale(barH, vec3(0.5f * scale, 0.06f * scale, 0.02f * scale));
        barH = rotate(barH, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], barH);

        mat4 barV = translate(mat4(1), position);
        barV = translate(barV, vec3(side * 0.95f * scale, 1.0f * scale, 1.14f * scale));
        barV = glm::scale(barV, vec3(0.06f * scale, 0.5f * scale, 0.02f * scale));
        barV = rotate(barV, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], barV);
    }

    // Small dormer on roof (center)
    {
        this->activeColor = vec3(0.85f, 0.85f, 0.85f) * 0.5f;
        mat4 dorm = translate(mat4(1), position);
        dorm = translate(dorm, vec3(0.0f, 2.05f * scale, 0.0f));
        dorm = glm::scale(dorm, vec3(0.6f * scale, 0.45f * scale, 0.6f * scale));
        dorm = rotate(dorm, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], dorm);

        // dormer window
        this->activeColor = vec3(0.55f, 0.75f, 0.95f) * 0.9f;
        mat4 dw = translate(mat4(1), position);
        dw = translate(dw, vec3(0.0f, 2.05f * scale, 0.31f * scale));
        dw = glm::scale(dw, vec3(0.35f * scale, 0.25f * scale, 0.02f * scale));
        dw = rotate(dw, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], dw);
    }

    // Porch steps
    {
        this->activeColor = vec3(0.18f, 0.12f, 0.08f);
        for (int s = 0; s < 2; ++s) {
            mat4 step = translate(mat4(1), position);
            step = translate(step, vec3(0.0f, 0.15f * s * scale, 1.35f * scale + 0.05f * s * scale));
            step = glm::scale(step, vec3(0.9f * scale - 0.15f * s * scale, 0.15f * scale, 0.25f * scale));
            step = rotate(step, -RADIANS(90.0f), vec3(0, 0, 1));
            RenderMesh(meshes["box"], shaders["TrainShader"], step);
        }
    }

    // Porch pillars (sides)
    {
        this->activeColor = vec3(0.95f, 0.95f, 0.95f) * 0.45f;
        for (int side = -1; side <= 1; side += 2) {
            mat4 pillar = translate(mat4(1), position);
            pillar = translate(pillar, vec3(side * 0.8f * scale, 1.05f * scale, 1.3f * scale));
            pillar = glm::scale(pillar, vec3(0.12f * scale, 1.1f * scale, 0.12f * scale));
            // Use sphere scaled tall to emulate a rounded pillar (box would also work)
            pillar = rotate(pillar, -RADIANS(90.0f), vec3(0, 0, 1));
            RenderMesh(meshes["sphere"], shaders["TrainShader"], pillar);
        }
    }

    // Optional small decoration: flower box under one window
    {
        this->activeColor = vec3(0.5f, 0.25f, 0.15f);
        mat4 box = translate(mat4(1), position);
        box = translate(box, vec3(-0.95f * scale, 0.75f * scale, 1.18f * scale));
        box = glm::scale(box, vec3(0.45f * scale, 0.15f * scale, 0.08f * scale));
        box = rotate(box, -RADIANS(90.0f), vec3(0, 0, 1));
        RenderMesh(meshes["box"], shaders["TrainShader"], box);

        // flowers (small spheres)
        this->activeColor = vec3(0.9f, 0.2f, 0.6f);
        for (int i = 0; i < 3; ++i) {
            mat4 fl = translate(mat4(1), position);
            fl = translate(fl, vec3(-1.05f * scale + i * 0.2f * scale, 0.85f * scale, 1.23f * scale));
            fl = glm::scale(fl, vec3(0.07f * scale));
            fl = rotate(fl, -RADIANS(90.0f), vec3(0, 0, 1));
            RenderMesh(meshes["sphere"], shaders["TrainShader"], fl);
        }
    }
}
void Tema2::RenderSecondaryStation(CV3& position, CV3& wallColor, CV3& color, CF scale)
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
void Tema2::InitStartButton() {
    constexpr float btnW = 300.0f, btnH = 100.0f;

    startBtnSize = vec2(btnW, btnH);
    startBtnPos = vec2(i_to_f(resolution.x) * 0.5f - btnW * 0.5f,
                            i_to_f(resolution.y) * 0.5f - btnH * 0.5f);
    startButtonInitialized = true;
}
void Tema2::InitEndScreen() {
    if (endButtonsInitialized) return;

    constexpr float btnW = 280.0f;
    constexpr float btnH = 64.0f;
    endBtnSize = vec2(btnW, btnH);

    // centrează două butoane sub titlu
    CF cx = i_to_f(resolution.x) * 0.5f;
    CF cy = i_to_f(resolution.y) * 0.5f;

    constexpr float spacing = 30.0f;
    endBtnRestartPos = vec2(cx - btnW - spacing * 0.5f, cy + 60.0f);
    endBtnMainPos    = vec2(cx + spacing * 0.5f,              cy + 60.0f);

    endButtonsInitialized = true;
}
void Tema2::ResetGame() {
    // Exemplu minimal:
    res.clear();
    score = 0.0;
    level = 1;
    elapsedTimeGame = 0.0f;
    currentGridPos = ivec2(0, 0);
    nextGridPos = currentGridPos;
    autoMove = false;
    autoMoveDirection = 1;
    tileProgress = 0.0f;
    trainYaw = 0.0f;
    elapsedTimeToDrop = 0.0f;

    // Reset overlay flags
    endGame = false;
    endFade = 0.0f;
    endPulse = 0.0f;
    startGame = true; // pornește jocul imediat după restart (sau false dacă vrei să arăți Start screen)
}
void Tema2::Update(float deltaTimeSeconds)
{
    if (!startGame) {
        // animare puls
        startPulse += deltaTimeSeconds;
        float pulseScale = 1.0f + 0.06f * sinf(startPulse * 3.0f); // frecvență + amplitudine

        // desen overlay semi-transparent
        glDisable(GL_DEPTH_TEST);
        RenderScreenRectangle(vec2(0.0f, 0.0f),
                              vec2(i_to_f(resolution.x), i_to_f(resolution.y)),
                              vec3(0.0f, 0.0f, 0.0f) * 0.6f); // poți face funcție care acceptă alpha

        // desen buton (folosim scalare centrată)
        vec2 btnCenter = startBtnPos + startBtnSize * 0.5f;
        vec2 scaledSize = startBtnSize * pulseScale;
        vec2 drawPos = btnCenter - scaledSize * 0.5f;

        // culoare buton
        constexpr auto btnColor = vec3(0.9f, 0.75f, 0.1f);

        RenderScreenRectangle(drawPos, scaledSize, btnColor);

        // text START centrat în buton
        std::string text = "START";
        // poziția textului: aproximativ centrat (ajustează offset dacă textRenderer are alt anchor)
        float textScale = 2.0f; // mărimea textului — ajustează la need
        // compute approximate center position (textRenderer->RenderText folosește bottom-left origin)
        float textX = btnCenter.x - (text.size() * 10.0f * 0.5f) * textScale; // aproximație lățime char ~10px
        float textY = btnCenter.y - 12.0f * textScale; // baseline adjust

        textRenderer->RenderText(text, textX, textY, textScale, vec3(0.0f, 0.0f, 0.0f));

        glEnable(GL_DEPTH_TEST);

        // nu executăm restul Update până jocul nu pornește
        return;
    }
    if (endGame) {
        // animatii overlay
        endFade += deltaTimeSeconds / endFadeDuration;
        if (endFade > 1.0f) endFade = 1.0f;
        endPulse += deltaTimeSeconds;
        float pulseScale = 1.0f + 0.04f * sinf(endPulse * 3.0f);

        // background semi-transparent cu alpha endFade
        glDisable(GL_DEPTH_TEST);
        auto bgColor = vec3(0.0f, 0.0f, 0.0f);
        RenderScreenRectangle(vec2(0.0f, 0.0f),
                              vec2(i_to_f(resolution.x), i_to_f(resolution.y)),
                              bgColor * (0.6f * endFade));

        // Titlu (de ex. endMessage)
        std::string title = endMessage.empty() ? "GAME OVER" : endMessage;
        float titleScale = 3.0f * pulseScale;

        float titleX = i_to_f(resolution.x) * 0.5f - (title.size() * 8.0f * 0.5f) * titleScale;
        float titleY = i_to_f(resolution.y) * 0.5f + 80.0f;
        textRenderer->RenderText(title, titleX, titleY, titleScale, vec3(1.0f, 0.95f, 0.4f));

        // STATISTICI: Score, Time, Level
        std::stringstream ss;
        ss << "Score: " << std::fixed << std::setprecision(1) << score;
        textRenderer->RenderText(ss.str(), i_to_f(resolution.x) * 0.5f - 120.0f, i_to_f(resolution.y) * 0.5f + 20.0f, 1.2f, vec3(1));
        ss.str(""); ss.clear();
        int totalSeconds = d_to_i(elapsedTimeGame);
        ss << "Time: " << (totalSeconds / 60) << ":" << std::setfill('0') << std::setw(2) << (totalSeconds % 60);
        textRenderer->RenderText(ss.str(), i_to_f(resolution.x) * 0.5f - 120.0f, i_to_f(resolution.y) * 0.5f - 6.0f, 1.2f, vec3(1));
        ss.str(""); ss.clear();
        ss << "Level: " << level;
        textRenderer->RenderText(ss.str(), i_to_f(resolution.x) * 0.5f - 120.0f, i_to_f(resolution.y) * 0.5f - 36.0f, 1.2f, vec3(1));


        glEnable(GL_DEPTH_TEST);
        return;
    }
    UpdateAutoMove(deltaTimeSeconds);

    elapsedTimeGame += deltaTimeSeconds;
    elapsedTimeToPick += deltaTimeSeconds;
    elapsedTimeToDrop += deltaTimeSeconds;

    auto housesAdditionalCol = vec3(0.9f, 0.8f, 0.6f);
    vector secStationsPos = {vec3(-20, 0, -20), vec3(20, 0, -24), vec3(75, 0, -22)};
    auto principalStationPos = vec3(-75, 0, -5);
    RenderPrincipalStation(principalStationPos, BLACK, YELLOW, 2.3f);
    RenderSecondaryStation(secStationsPos[0], GRAIN_COLOR, housesAdditionalCol, 1.0f);
    RenderSecondaryStation(secStationsPos[1], STONE_COLOR, housesAdditionalCol, 1.0f);
    RenderSecondaryStation(secStationsPos[2], WOOD_COLOR, housesAdditionalCol, 1.0f);
    if (!autoMove and elapsedTimeToPick > cooldownTime) {
        elapsedTimeToPick = 0;
        cout << "Suntem pe stop: \n";
        cout << "trainPosition: " << trainPosition << '\n';
        for (size_t i = 0; i < secStationsPos.size(); ++i) {
            cout << "\tsecStation[" << i << "] = " << secStationsPos[i] << '\n';
            vec3 diff = secStationsPos[i] - trainPosition;

            if (fabs(diff.x) < 6.0f && fabs(diff.z) < 6.0f && !autoMove) {
                cout << "La statia " << i << " adaugam ";
                ResourceType toAdd;
                if (i == 0) {toAdd = GRAINS; cout << "GRAINS\n";}
                else if (i == 1) {toAdd = ROCK; cout << "ROCK\n";}
                else /* i == 2 */ {toAdd = WOOD; cout << "WOOD\n";}

                if (res.size() < 6)
                    res.push_back(toAdd);
            }
        }
    }
    if (!autoMove and elapsedTimeToDrop > cooldownTime) {
        elapsedTimeToDrop = 0;
        cout <<"DROP:  " << "trainPosition: " << trainPosition << '\n';
        cout << "\t\tstationPosition: " << principalStationPos << '\n';
        vec3 diff = principalStationPos - trainPosition;
        if (fabs(diff.x) < 13.0f and fabs(diff.z) < 6.0f && !autoMove) {
            if (!res.empty()) {
                ResourceType pick = res[res.size() - 1];
                res.pop_back();
                switch (pick) {
                    case GRAINS:
                        score += 1.2;
                        break;
                    case WOOD:
                        score += 1.35;
                        break;
                    case ROCK:
                        score += 1.5;
                        break;
                    default: break;
                }
            }
        }
    }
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

        CI row = f_to_i(position.x);   // rând
        CI col = f_to_i(position.y);   // coloană

        CF xPos = (position.y - plateau_width / 2.0f) * squareTileSize;   // coloana -> X
        CF zPos = (position.x - plateau_length / 2.0f) * squareTileSize;  // rand -> Z
        auto basePos = vec3(xPos, 0.41f, zPos); // referința de poziționare pentru structuri

        // vecini (în ordinea: sus, jos, stânga, dreapta)
        bool nUp    = (row - 1 >= 0)                      && railGrid[row - 1][col];
        bool nDown  = (row + 1 <  plateau_length)        && railGrid[row + 1][col];
        bool nLeft  = (col - 1 >= 0)                     && railGrid[row][col - 1];
        bool nRight = (col + 1 <  plateau_width)         && railGrid[row][col + 1];

        const int neighborCount = b_to_i(nUp) + b_to_i(nDown) + b_to_i(nLeft) + b_to_i(nRight);

        auto drawRailCylinder = [&](const vec3 &pos, CB orientX, CF lengthScale = 1.0f) {
            mat4 m = translate(mat4(1), pos);
            if (orientX) m = rotate(m, RADIANS(90.0f), vec3(0, 1, 0)); // cylinder Z -> X
            // apply scale: keep radius unchanged (Y/X depending on), shorten/lengthen along axis
            if (orientX) m = scale(m, vec3(lengthScale, 1.0f, 1.0f));
            else          m = scale(m, vec3(1.0f, 1.0f, lengthScale));
            RenderMesh(meshes["rail_cylinder"], shaders["TrainShader"], m);
        };

        // sleeper rendering helper (boxes perpendicular to rails)
        auto drawSleepers = [&](CB horizontal) {
            this->activeColor = vec3(0.12f, 0.08f, 0.06f);
            constexpr float spacing = (squareTileSize * 0.16f);
            // center sleepers around basePos.z/basePos.x
            for (int s = -2; s <= 2; ++s) {
                mat4 sl = translate(mat4(1), basePos + vec3(0.0f, -0.02f, i_to_f(s) * spacing));
                if (horizontal) {
                    sl = rotate(sl, RADIANS(90.0f), vec3(0, 1, 0)); // rotate so box aligns perpendicular
                    sl = scale(sl, vec3(0.35f * squareTileSize, 0.02f, 0.03f * squareTileSize));
                } else {
                    sl = scale(sl, vec3(0.35f * squareTileSize, 0.02f, 0.03f * squareTileSize));
                }
                RenderMesh(meshes["box"], shaders["TrainShader"], sl);
            }
        };

        if (type == PLAIN) {
            // Decide orientation:
            const bool straightHorizontal = (nLeft || nRight) && !(nUp || nDown);
            const bool straightVertical   = (nUp || nDown)   && !(nLeft || nRight);
            const bool cross              = (neighborCount >= 3); // intersection / T / cross

            this->activeColor = vec3(0.15f, 0.15f, 0.15f);

            if (straightHorizontal) {
                // two long rails along X
                drawRailCylinder(basePos + vec3(0.0f, 0.0f,  0.25f * squareTileSize), true, 1.0f);
                drawRailCylinder(basePos + vec3(0.0f, 0.0f, -0.25f * squareTileSize), true, 1.0f);
                drawSleepers(true);
            }
            else if (straightVertical) {
                // two long rails along Z
                drawRailCylinder(basePos + vec3( 0.25f * squareTileSize, 0.0f, 0.0f), false, 1.0f);
                drawRailCylinder(basePos + vec3(-0.25f * squareTileSize, 0.0f, 0.0f), false, 1.0f);
                drawSleepers(false);
            }
            else if (cross) {
                // draw full cross (both orientations)
                drawRailCylinder(basePos + vec3(0.0f, 0.0f,  0.25f * squareTileSize), true, 1.0f);
                drawRailCylinder(basePos + vec3(0.0f, 0.0f, -0.25f * squareTileSize), true, 1.0f);
                drawRailCylinder(basePos + vec3( 0.25f * squareTileSize, 0.0f, 0.0f), false, 1.0f);
                drawRailCylinder(basePos + vec3(-0.25f * squareTileSize, 0.0f, 0.0f), false, 1.0f);
                drawSleepers(true); // sleepers look fine for intersection
            }
            else {
                // corner case or simple 2-neighbor corner: draw short segments toward each neighbor
                constexpr float shortScale = 0.6f; // shorten segments a bit for corner look
                if (nLeft)  drawRailCylinder(basePos + vec3(-0.18f * squareTileSize, 0.0f, 0.0f), true, shortScale);
                if (nRight) drawRailCylinder(basePos + vec3(+0.18f * squareTileSize, 0.0f, 0.0f), true, shortScale);
                if (nUp)    drawRailCylinder(basePos + vec3(0.0f, 0.0f, -0.18f * squareTileSize), false, shortScale);
                if (nDown)  drawRailCylinder(basePos + vec3(0.0f, 0.0f, +0.18f * squareTileSize), false, shortScale);

                // draw a few small sleepers centered (still looks okay)
                drawSleepers((nLeft || nRight));
            }
        }
        else if (type == STREAM) {
            // Pod: orient deck depending on neighbors (prefer axis with neighbors)
            this->activeColor = vec3(0.45f, 0.35f, 0.25f); // lemn / pod
            bool orientX = (nLeft || nRight) && !(nUp || nDown);
            bool orientZ = (nUp || nDown)   && !(nLeft || nRight);

            mat4 deck = translate(mat4(1), basePos + vec3(0.0f, 0.22f, 0.0f));
            if (orientX) {
                deck = rotate(deck, RADIANS(90.0f), vec3(0, 1, 0));
                deck = scale(deck, vec3(0.9f * squareTileSize, 0.05f * squareTileSize, 0.9f * squareTileSize));
            } else if (orientZ) {
            //     deck = scale(deck, vec3(0.9f * squareTileSize, 0.05f * squareTileSize, 0.9f * squareTileSize));
            // } else {
                // default: use Z orientation
                deck = scale(deck, vec3(0.9f * squareTileSize, 0.05f * squareTileSize, 0.9f * squareTileSize));
            }
            RenderMesh(meshes["box"], shaders["TrainShader"], deck);

            // Suporturi laterale (sub deck) - rotate supports same as deck for alignment
            this->activeColor = vec3(0.2f, 0.15f, 0.12f);
            mat4 supL = translate(mat4(1), basePos + vec3(-0.4f * squareTileSize, -0.2f, 0.0f));
            mat4 supR = translate(mat4(1), basePos + vec3( 0.4f * squareTileSize, -0.2f, 0.0f));
            if (orientX) {
                supL = rotate(supL, RADIANS(90.0f), vec3(0, 1, 0));
                supR = rotate(supR, RADIANS(90.0f), vec3(0, 1, 0));
            }
            supL = scale(supL, vec3(0.1f * squareTileSize, 0.4f * squareTileSize, 0.1f * squareTileSize));
            supR = scale(supR, vec3(0.1f * squareTileSize, 0.4f * squareTileSize, 0.1f * squareTileSize));
            RenderMesh(meshes["box"], shaders["TrainShader"], supL);
            RenderMesh(meshes["box"], shaders["TrainShader"], supR);
        }
        else if (type == MOUNTAIN) {
            // Tunel: două stâlpi + grindă orizontală deasupra
            this->activeColor = vec3(0.25f, 0.18f, 0.12f); // culoare piatră
            // left pillar
            mat4 pL = translate(mat4(1), basePos + vec3(-0.35f * squareTileSize, 0.45f, 0.0f));
            pL = scale(pL, vec3(0.15f * squareTileSize, 0.9f * squareTileSize, 0.9f * squareTileSize));
            pL = rotate(pL, RADIANS(90.0f), vec3(0, 1, 0));
            RenderMesh(meshes["box"], shaders["TrainShader"], pL);

            // right pillar
            mat4 pR = translate(mat4(1), basePos + vec3(0.35f * squareTileSize, 0.45f, 0.0f));
            pR = scale(pR, vec3(0.15f * squareTileSize, 0.9f * squareTileSize, 0.9f * squareTileSize));
            pR = rotate(pR, RADIANS(90.0f), vec3(0, 1, 0));
            RenderMesh(meshes["box"], shaders["TrainShader"], pR);

            // top lintel (grindă)
            mat4 lint = translate(mat4(1), basePos + vec3(0.0f, 2.35f, 0.0f));
            lint = scale(lint, vec3(0.7f * squareTileSize, 0.12f * squareTileSize, 0.9f * squareTileSize));
            lint = rotate(lint, RADIANS(90.0f), vec3(0, 1, 0));
            RenderMesh(meshes["box"], shaders["TrainShader"], lint);

            this->activeColor = vec3(0.22f, 0.16f, 0.11f);
            mat4 arch = translate(mat4(1), basePos + vec3(0.0f, 0.85f, 0.0f));
            arch = rotate(arch, RADIANS(90.0f), vec3(1, 0, 0));
            arch = scale(arch, vec3(0.7f, 0.7f, 0.9f) * 0.5f);
            RenderMesh(meshes["rail_cylinder"], shaders["TrainShader"], arch);
        }
    }
    // ============================ 3. TRAIN ============================
    {
        constexpr float trainFlip = RADIANS(180.0f);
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
        ss2 << "Score: " << setfill('0') << setw(5) << score;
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

        // Sina 1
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

    int offsetY = 20, spacing = 5, barHeight = 14;
    for (int i = 0; i < resourceCount; i++) {
        if (i < res.size()) {
            switch (res[i]) {
                case GRAINS:
                    RenderScreenRectangle(vec2(210, (offsetY + spacing) * i),
                        vec2(60, barHeight), GRAIN_COLOR, true);
                    break;
                case WOOD:
                    RenderScreenRectangle(vec2(210, (offsetY + spacing) * i),
                         vec2(60, barHeight), WOOD_COLOR, true);
                    break;
                case ROCK:
                    RenderScreenRectangle(vec2(210, (offsetY + spacing) * i),
                         vec2(60, barHeight), STONE_COLOR, true);
                    break;
                default: break;
            }
        } else
        RenderScreenRectangle(vec2(210, (offsetY + spacing) * i),
            vec2(60, barHeight), vec3(1, 0, 0));
    }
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
    auto borderModel = mat4(1);
    borderModel = translate(borderModel, vec3(-halfExtent, 0.0f, -halfExtent));
    borderModel = rotate(borderModel, RADIANS(-90.0f), vec3(1.0f, 0.0f, 0.0f));
    borderModel = scale(borderModel, vec3(2.0f * halfExtent, 1.0f, 2.0f * halfExtent));

    activeColor = vec3(0.0f, 0.0f, 0.0f);
    glLineWidth(1.0f);
    RenderMesh(meshes["minimap_border"], shader, borderModel);

    camera = oldCamera;
    projectionMatrix = oldProjection;

    // ---------- RESTABILIRE VIEWPORT ----------
    glViewport(0, 0, resolution.x, resolution.y);
    glEnable(GL_DEPTH_TEST);
}
void Tema2::FrameEnd() {}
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
    // Toggle autoMove cu SPACE (edge detection)
    static bool spaceWasPressed = false;
    if (window->KeyHold(GLFW_KEY_SPACE)) {
        if (!spaceWasPressed) {
            autoMove = !autoMove;
            spaceWasPressed = true;
        }
    } else {
        spaceWasPressed = false;
    }
    if (!autoMove) {
        direction = ivec2(0, 0);

        // folosim else-if pentru a alege o singură direcție, ca în exemplul corect
        if (window->KeyHold(GLFW_KEY_W))      direction.y = 1;
        else if (window->KeyHold(GLFW_KEY_S)) direction.y = -1;
        else if (window->KeyHold(GLFW_KEY_A)) direction.x = -1;
        else if (window->KeyHold(GLFW_KEY_D)) direction.x = 1;

        if (direction != ivec2(0, 0)) {
            const ivec2 target = currentGridPos + direction;

            if (target.x >= 0 && target.x < plateau_length &&
                target.y >= 0 && target.y < plateau_width &&
                railGrid[target.x][target.y]) {

                nextGridPos = target;

                int currentIdx = -1, nextIdx = -1;

                for (int i = 0; i < static_cast<int>(rails.size()); i++) {
                    if (rails[i].position == currentGridPos) currentIdx = i;
                    if (rails[i].position == nextGridPos)    nextIdx = i;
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

    // Control cameră cu RIGHT CLICK + WASD (doar când nu suntem în autoMove)
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT) && !autoMove)
    {
        CF cameraSpeed = trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_W)) camera->MoveForward(deltaTime * trainSpeed);
        if (window->KeyHold(GLFW_KEY_S)) camera->MoveForward(-deltaTime * trainSpeed);
        if (window->KeyHold(GLFW_KEY_A)) camera->TranslateRight(-deltaTime * trainSpeed);
        if (window->KeyHold(GLFW_KEY_D)) camera->TranslateRight(deltaTime * trainSpeed);
        if (window->KeyHold(GLFW_KEY_Q)) camera->TranslateUpward(-cameraSpeed);  // Q = jos
        if (window->KeyHold(GLFW_KEY_E)) camera->TranslateUpward(cameraSpeed);   // E = sus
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
    if (key == GLFW_KEY_0) {
        endGame = true;
    }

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
void Tema2::OnMouseBtnPress(CI mouseX, CI mouseY, CI button, int mods) {
    if (startGame) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT or
        button == GLFW_MOUSE_BUTTON_RIGHT or
        button == GLFW_MOUSE_BUTTON_MIDDLE)
    {
        if (!startGame)
            startGame = true;
    }
}
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height) {}