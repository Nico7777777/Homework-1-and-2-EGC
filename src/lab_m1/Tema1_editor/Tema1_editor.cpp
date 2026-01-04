#include "lab_m1/Tema1_editor/Tema1_editor.h"

#include <iostream>
#include <iomanip>
// #include <ranges>
#include <fstream>
#include <random>
#include <vector>

#include "../Tema1/ob2D.h"
#include "components/text_renderer.h"
// #include "lab_m1/lab3/object2D.h"
#include "lab_m1/Tema1/Cannon.h"
#include "lab_m1/Tema1/engine.h"
#include "lab_m1/Tema1/Mushroom.h"
#include "lab_m1/Tema1/transform2D.h"

using namespace std;
using namespace m1;
// using std::views;

auto ONE = glm::mat3(1);
CV3 LIGHT_BLUE = glm::vec3(0.67f, 0.84f, 0.9f); // bleu

bool Tema1_editor::CheckCollisionAABB(CF ax, CF ay, CF aW, CF aH,
                               CF bx, CF by, CF bW, CF bH)
{
    // Verifică dacă A e în afara lui B
    if (ax + aW < bx || // 'A' on left of 'B'
        ax > bx + bW || // 'A' on right of 'B'
        ay + aH < by || // 'A' is above 'B'
        ay > by + bH)   // 'A' is below 'B'
    {
        return false;
    }
    return true;
}
void Tema1_editor::flood_fill(CI i, CI j) {
    if (i < 0 || i >= numRows || j < 0 || j >= numCols)
        return;
    if (matrix[i][j] == EMPTY || visited[i][j])
        return;

    visited[i][j] = true;

    flood_fill(i + 1, j);
    flood_fill(i, j + 1);
    flood_fill(i - 1, j);
    flood_fill(i, j - 1);
}
bool Tema1_editor::CheckConex(){

    int i_start = -1, j_start = -1;
    int i, j;

    for (i = 0; i < numRows; ++i) {
        for (j = 0; j < numCols; ++j)
            if (matrix[i][j] != EMPTY) {
                i_start = i;
                j_start = j;
                break;
            }
        if (i_start != -1) break;
    }
    if (i_start == -1 or i_start + j_start == 25)
            return true;

    memset(visited, 0, sizeof(visited));
    flood_fill(i_start, j_start);

    for (i = 0; i < numRows; ++i)
        for (j = 0; j < numCols; ++j)
            if (!visited[i][j] and matrix[i][j] != EMPTY)
                return false;


    for (j = 0; j < numCols; ++j) {
        for (i = 0; i < numRows; ++i)
            if (matrix[i][j] == ENGINE) {
                std::cout <<"Am gasit ENGINE: (" << i << ", " << j <<")\n";
                for (int k = i - 1; k >= 0; --k)
                    if (matrix[k][j] != EMPTY) {
                        std::cout << "Alt block: (" << k << ", " << j << ")\n";
                        return false;
                    }
            }
    }

    return true;
}
bool Tema1_editor::CheckStart(){
    if (pieces == 10)
        return false;

    const bool e_conex = CheckConex();
    if (not e_conex)
        return false;

    return true;
}
void Tema1_editor::doRedLine(unordered_map<string, Mesh *> &meshes,
                             S_ name, const glm::vec3 leftBottom) const {
    meshes[name] = ob2D::CreateRectangle(name, leftBottom,
    RED, leftBarWidth, newLinesThickness, true);
}
Mesh* CreateStartButton(const std::string &name, CV3 leftBottomCorner, CF length, CV3 color)
{
    CV3 corner = leftBottomCorner;

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner + glm::vec3(0, 0, 0), color),
        VertexFormat(corner + glm::vec3(length, 0, 0), color),
        VertexFormat(corner + glm::vec3(length, length, 0), color),
        VertexFormat(corner + glm::vec3(0, length, 0), color),
        VertexFormat(corner + glm::vec3(length * 0.5f, length * 0.5f, 0), color)
    };

    // Unim punctele pentru a forma 3 triunghiuri care compun forma
    const std::vector<u_int> indices =
    {
        0, 4, 3, // Triunghiul din stânga (baza mare)
        0, 1, 4, // Triunghiul de jos ("aripa" de jos)
        3, 4, 2  // Triunghiul de sus ("aripa" de sus)
    };

    // Boilerplate standard pentru crearea mesh-ului
    const auto mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}
Tema1_editor::Tema1_editor() : bp(Boilerplate::GetInstance()), // the boilerplate - most important part
                               m_innerPaddingX(0), m_innerPaddingY(0), gridWidth(0), gridHeight(0), // coloured lines
                               DragMushroom(false), DragCannon(false), DragEngine(false), DragBlock(false), // dragging
                                mouseWorldPos(){
    // Set camera in 2D orthographic mode
    resolution = window->GetResolution(); // 1280 x 720

    constexpr int startX = 100, startY = 100;

    startSquareButton = glm::vec2(startX, startY);


    // =================================== DIMENSIUNI LAYOUT ===================================
    // left subscreen lines(red line)
    leftBarWidth = 180.0f;
    topBarHeight = 100.0f;
    borderThickness = 2.0f;

    // right subscreen lines(exterior blue rectangle)
    gridPadding = 20.0f;
    gridX = leftBarWidth + borderThickness + gridPadding;
    gridY = gridPadding; // Y-ul de jos al chenarului

    // grid general vars (blue rectangle)
    gridWidth = i_to_f(resolution.x) - gridX - gridPadding;
    gridHeight = i_to_f(resolution.y) - topBarHeight - borderThickness - gridY - gridPadding;
}


Tema1_editor::~Tema1_editor() = default;

void Tema1_editor::Init() {
    const auto camera = GetSceneCamera();
    camera->SetOrthographic(0, i_to_f(resolution.x), 0,
                        i_to_f(resolution.y), 0.01f, 400);
    camera->SetPosition(glm::vec3(0, 0, 50));
    camera->SetRotation(glm::vec3(0));
    camera->Update();
    GetCameraInput()->SetActive(false);

    // =================================== CHENARE ROȘII (DIVIZOARE UI) ===================================
    meshes["red_line_vert"] = ob2D::CreateRectangle("red_line_vert",
        glm::vec3(leftBarWidth, 0, 0), RED,
        borderThickness, i_to_f(resolution.y), true);

    // =================================== LINII ROȘII NOI (CERINȚA TA) ===================================

    m_innerPaddingX = (gridWidth - totalSquareWidth) / (numCols + 1);
    m_innerPaddingY = (gridHeight - totalSquareHeight) / (numRows + 1);


    topBlueBorderY = gridY + gridHeight - 10.0f;
    bottomBlueBorderY = gridY - 10.0f;

    slotHeight = gridHeight / 3.0f;
    newLinesThickness = 1.0f;

    // Linia 1
    doRedLine(meshes, "new_red_1", glm::vec3(0, topBlueBorderY, 0));
    // Linia 2
    doRedLine(meshes, "new_red_2", glm::vec3(0, topBlueBorderY - slotHeight, 0));
    // Linia 3
    doRedLine(meshes, "new_red_3", glm::vec3(0, topBlueBorderY - 2 * slotHeight, 0));
    // Linia 4
    doRedLine(meshes, "new_red_4", glm::vec3(0, bottomBlueBorderY, 0));


    meshes["blue_border"] = ob2D::CreateRectangle("blue_border",
        glm::vec3(gridX, gridY, 0), BLUE, gridWidth, gridHeight, false);
    // constexpr float scale = topBarHeight * 0.8f; // Ex: 100 * 0.8 = 80.0f


    // =============================================== MUSHROOM ===============================================
    // Singleton of Mushroom
    const auto& mush = Mushroom2::getInstance(leftBarWidth, i_to_f(resolution.y), topBarHeight);

    // Mushroom icon
    meshes["mushroom_icon"] = Boilerplate::CreateMushroom(
        "mushroom_icon", mush.mushroomCorner, mush.scale,
        mush.MUSHROOM_CAP_COLOR, mush.MUSHROOM_STEM_COLOR, true
    );

    // Mushroom drag
    meshes["mushroom_drag"] = Boilerplate::CreateMushroom(
        "mushroom_drag", glm::vec3(0, 0, 0), mush.scale,
        mush.MUSHROOM_CAP_COLOR, mush.MUSHROOM_STEM_COLOR, true
    );

    this->mushroomIconCorner = glm::vec2(mush.mushroomCorner.x, mush.mushroomCorner.y);
    this->mushroomIconScale = mush.scale;
    this->DragMushroom = false;
    this->mouseWorldPos = glm::vec2(0, 0);
    // =============================================== CANNON ===============================================
    // Singleton of Cannon
    const auto& can = Cannon2::getInstance(topBlueBorderY, slotHeight, leftBarWidth);

    // Cannon icon
    meshes["cannon_icon"] = Boilerplate::CreateCannon(
        "cannon_icon", can.cannonCorner, can.cannonScale,
        can.CANNON_BASE_COLOR, can.CANNON_BODY_COLOR, true
        );

    // Cannon drag
    meshes["cannon_drag"] = Boilerplate::CreateCannon(
        "cannon_drag", glm::vec3(0, 0, 0), can.cannonScale,
        can.CANNON_BASE_COLOR, can.CANNON_BODY_COLOR, true
    );

    this->cannonIconScale = can.cannonScale;
    this->cannonIconCorner = glm::vec2(can.cannonCorner.x, can.cannonCorner.y);
    this->DragCannon = false;
    // ============================================ ENGINE MOTOR ============================================
    // Singleton of engine
    const auto& engi = engine2::getInstance(slotHeight, topBlueBorderY, leftBarWidth);

    // Engine icon
    meshes["engine_icon"] = Boilerplate::CreateEngineBlock(
        "engine_icon", engi.engineCorner, engi.scale,
        engi.BLOCK_COLOR, engi.FLAME_COLOR, true
    );

    // Engine drag
    meshes["engine_drag"] = Boilerplate::CreateEngineBlock(
        "engine_drag", glm::vec3(0, 0, 0), engi.scale,
        engi.BLOCK_COLOR, engi.FLAME_COLOR, true
    );
    this->engineIconScale = engi.scale;
    this->engineIconCorner = glm::vec2(engi.engineCorner.x, engi.engineCorner.y); // <-- LIPSEA ASTA
    this->DragEngine = false;
    // ============================================ BLOC SOLID ============================================
    CF slot_centerX = leftBarWidth / 2.0f;
    CF slot_centerY = topBlueBorderY - 2 * slotHeight - slotHeight / 2.0f;
    // meshes["solid_block"] = object2D::CreateRectangle(
    //     "solid_block", glm::vec3(slot_centerX - 40.0f, slot_centerY - slotHeight * 0.2f, 0),
    //     60.0f, 60.0f, GRAY, true);
    //
    // meshes["solid_block_drag"] = object2D::CreateRectangle(
    //     "solid_block_drag", glm::vec3(0, 0, 0),
    //     60.0f, 60.0f, GRAY, true
    // );
    this->blockIconCorner = glm::vec2(slot_centerX - 40.0f, slot_centerY - slotHeight * 0.2f);

    this->blockIconWidth = 100.0f;
    this->blockIconHeight = 105.0f;
    this->DragBlock = false;

    // =========================================== GRID PATRATELE ===========================================

    meshes["light_blue_square"] = ob2D::CreateRectangle(
        "light_blue_square", glm::vec3(0, 0, 0), LIGHT_BLUE,
        squareSize, squareSize, true);

    CF paddingX = (gridWidth - totalSquareWidth) / (numCols + 1);
    CF paddingY = (gridHeight - totalSquareHeight) / (numRows + 1);

    if (paddingX < 0 || paddingY < 0) {
        std::cout << "Avertisment: squareSize e prea mare! Pătratele se vor suprapune." << std::endl;
    }

    squarePositions.clear();

    float currentY = gridY + paddingY;
    for (int i = 0; i < numRows; ++i) {
        float currentX = gridX + paddingX;
        for (int j = 0; j < numCols; ++j) {
            squarePositions.emplace_back(currentX, currentY);
            currentX += (squareSize + paddingX);
        }
        currentY += (squareSize + paddingY);
    }


    // =========================================== VIETI VERZI ===========================================
    constexpr float lifeSquareSize = 40.0f; // green square size
    constexpr float lifeSquareGap = 49.0f; // gap between 2 consecutive squares
    // Spațiul dintre ele
    meshes["green_square"] = ob2D::CreateRectangle(
            "green_square", glm::vec3(0, 0, 0),
             GREEN, lifeSquareSize, lifeSquareSize, true
    );

    // Vertical alignment
    CF squareY = i_to_f(resolution.y) - topBarHeight / 2.0f - lifeSquareSize / 2.0f;

    // Horizontal alignment (+ padding)
    float currentX = leftBarWidth + borderThickness + 30.0f; // Un padding de 30px

    for (int i = 0; i < pieces; ++i) {
        greenSquarePositions.emplace_back(currentX, squareY);
        currentX += lifeSquareSize + lifeSquareGap;
    }

    // ================================== START BUTTON ======================================
    currentX = leftBarWidth + borderThickness + 30.0f + 10 * ( lifeSquareSize + lifeSquareGap);
    startSquareButton = glm::vec2(currentX, squareY);

    // GREEN start button (it's ok)
    meshes["start_button_green"] = CreateStartButton(
        "start_button_green", glm::vec3(0, 0, 0),
        lifeSquareSize, GREEN
    );

    // 2. RED start button (not ok)
    meshes["start_button_red"] = CreateStartButton(
        "start_button_red", glm::vec3(0, 0, 0),
        lifeSquareSize, RED
    );

}

void Tema1_editor::FrameStart()
{
    glClearColor(0, 0, 0, 1);  // fundal negru
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(0, 0, resolution.x, resolution.y);
    glDisable(GL_DEPTH_TEST);
}


void Tema1_editor::Update(CF deltaTimeSeconds) {
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const auto staticMatrix = ONE;

    // ------------------------------------- RED LINES & BLUE OUTLINE ----------------------------------------------------
    RenderMesh2D(meshes["blue_border"], shaders["VertexColor"], staticMatrix);

    RenderMesh2D(meshes["red_line_vert"], shaders["VertexColor"], staticMatrix);
    for (const auto i : {1,2,3,4})
        RenderMesh2D(meshes["new_red_" + std::to_string(i)], shaders["VertexColor"], staticMatrix);

    // ------------------------------------------ PIECES --------------------------------------------------
    RenderMesh2D(meshes["mushroom_icon"], shaders["VertexColor"], staticMatrix);
    RenderMesh2D(meshes["cannon_icon"], shaders["VertexColor"], staticMatrix);
    RenderMesh2D(meshes["engine_icon"], shaders["VertexColor"], staticMatrix);
    RenderMesh2D(meshes["solid_block"], shaders["VertexColor"], staticMatrix);

    glm::mat3 modelMatrix;
    for (int i = 0; i < numRows; ++i)
    {
        for (int j = 0; j < numCols; ++j)
        {
            const glm::vec2 pos = squarePositions[i * numCols + j];

            if (matrix[i][j] != EMPTY)
            {
                modelMatrix = ONE * transform2D::Translate(pos.x, pos.y);

                switch (matrix[i][j]) {
                    case MUSHROOM:
                    modelMatrix = ONE * transform2D::Translate(
                        pos.x + 0.135f * mushroomIconScale,
                        pos.y + 0.22f * mushroomIconScale);
                        RenderMesh2D(meshes["mushroom_drag"], shaders["VertexColor"], modelMatrix);
                        break;
                    case CANNON:
                        modelMatrix = ONE * transform2D::Translate(
                            pos.x - 0.18f * cannonIconScale,
                            pos.y);
                        RenderMesh2D(meshes["cannon_drag"], shaders["VertexColor"], modelMatrix);
                        break;
                    case ENGINE:
                        modelMatrix = ONE * transform2D::Translate(
                            pos.x,
                            pos.y - 0.1f * engineIconScale);
                        RenderMesh2D(meshes["engine_drag"], shaders["VertexColor"], modelMatrix);
                        break;
                    case SOLID_BLOCK:
                        RenderMesh2D(meshes["solid_block_drag"], shaders["VertexColor"], modelMatrix);
                        break;
                    default:
                        break;
                }
            } else {
                modelMatrix = ONE * transform2D::Translate(pos.x, pos.y);
                RenderMesh2D(meshes["light_blue_square"], shaders["VertexColor"], modelMatrix);
            }
            // am terminat de randat patratul cu indicii (i, j)
        }
    }

    // ---------------------------------------- START BUTTON ----------------------------------------
    int i = 0;
    for (const auto& pos : greenSquarePositions)
    {
        if (i >= pieces)
            break;
        i++;
        modelMatrix = ONE * transform2D::Translate(pos.x, pos.y);

        // Randăm aceeași meșă ("green_square") la noua poziție
        RenderMesh2D(meshes["green_square"], shaders["VertexColor"], modelMatrix);
    }

    // ---------------------------------------- GREEN LIFE SQUARES ----------------------------------------
    modelMatrix = ONE * transform2D::Translate(startSquareButton.x, startSquareButton.y);
    if (CheckStart())
        RenderMesh2D(meshes["start_button_green"], shaders["VertexColor"], modelMatrix);
    else
        RenderMesh2D(meshes["start_button_red"], shaders["VertexColor"], modelMatrix);


    // ---------------------------------------- DRAGGING PIECES ---------------------------------------------
    if (DragMushroom)
    {
        // std::cout << "miscare ciuperca\n";
        CF dragX = mouseWorldPos.x - mushroomIconScale / 2.0f + mushroomIconScale * 0.2f;
        CF dragY = mouseWorldPos.y - mushroomIconScale / 2.0f + mushroomIconScale * 0.3f;

        modelMatrix = ONE * transform2D::Translate(dragX, dragY);

        RenderMesh2D(meshes["mushroom_drag"], shaders["VertexColor"], modelMatrix);
    }
    else if (DragCannon)
    {
        // std::cout << "miscare cannon\n";
        CF dragX = mouseWorldPos.x - cannonIconScale / 2.0f + cannonIconScale * 0.1f;
        CF dragY = mouseWorldPos.y - cannonIconScale / 2.0f + cannonIconScale * 0.1f;

        modelMatrix = ONE * transform2D::Translate(dragX, dragY);

        RenderMesh2D(meshes["cannon_drag"], shaders["VertexColor"], modelMatrix);
    }
    else if (DragEngine) {
        // std::cout << "miscare engine\n";
        CF dragX = mouseWorldPos.x - engineIconScale / 2.0f;
        CF dragY = mouseWorldPos.y - engineIconScale / 2.0f;

        modelMatrix = ONE * transform2D::Translate(dragX, dragY);

        RenderMesh2D(meshes["engine_drag"], shaders["VertexColor"], modelMatrix);
    }
    else if (DragBlock) {
        // std::cout << "miscare block\n";
        CF dragX = mouseWorldPos.x - blockIconScale / 2.0f;
        CF dragY = mouseWorldPos.y - blockIconScale / 2.0f;

        modelMatrix = ONE * transform2D::Translate(dragX, dragY);

        RenderMesh2D(meshes["solid_block_drag"], shaders["VertexColor"], modelMatrix);
    }
}


void Tema1_editor::FrameEnd() {
    glEnable(GL_DEPTH_TEST);
}


void Tema1_editor::OnInputUpdate(CF deltaTime, int mods){}

// În Tema1_editor.cpp

void Tema1_editor::OnMouseBtnPress(CI mouseX, CI mouseY, CI button, CI mods)
{
    if (button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        CF worldX = i_to_f(mouseX);
        CF worldY = i_to_f(resolution.y - mouseY);

        // =================== mushroom collision =====================
        const bool collidedMushroom = CheckCollisionAABB(
            worldX, worldY, 1.0f, 1.0f,
            mushroomIconCorner.x, mushroomIconCorner.y,
            mushroomIconScale, mushroomIconScale
        );
        if (collidedMushroom) {
            DragMushroom = true;
            return;
        }

        // ===================- cannon collision =======================
        const bool collidedCannon = CheckCollisionAABB(
            worldX, worldY, 1.0f, 1.0f,
            cannonIconCorner.x, cannonIconCorner.y,
            cannonIconScale, cannonIconScale
        );
        if (collidedCannon) {
            DragCannon = true;
            return;
        }

        // ==================== engine collision ========================
        const bool collidedEngine = CheckCollisionAABB(
            worldX, worldY, 0.0f, 0.0f,
            engineIconCorner.x, engineIconCorner.y,
            engineIconScale, engineIconScale
        );
        if (collidedEngine) {
            DragEngine = true;
            return;
        }

        // ==================== block collision ========================
        const bool collidedBlock = CheckCollisionAABB(
            worldX, worldY, 1.0f, 1.0f,
            blockIconCorner.x, blockIconCorner.y,
            blockIconWidth, blockIconHeight
        );
        if (collidedBlock)
            DragBlock = true;

           // ===================== CHECK CLICK ON EXISTING GRID PIECES =====================
        if (!DragMushroom and !DragCannon and !DragEngine and !DragBlock)
        {
            // convert mouse to grid coordinates
            CF relativeX = worldX - (gridX + m_innerPaddingX);
            CF relativeY = worldY - (gridY + m_innerPaddingY);

            if (relativeX >= 0 && relativeY >= 0)
            {
                CF blockWidth = squareSize + m_innerPaddingX;
                CF blockHeight = squareSize + m_innerPaddingY;

                CI col = f_to_i(floor(relativeX / blockWidth));
                CI row = f_to_i(floor(relativeY / blockHeight));

                if (row >= 0 && row < numRows && col >= 0 && col < numCols)
                {
                    switch (matrix[row][col]) {
                        case MUSHROOM:
                            std::cout << "Picked existing MUSHROOM at (" << row << ", " << col << ")\n";

                            ++pieces;
                            RemoveMushroom(row, col);     // funcție pe care o adaug mai jos
                            DragMushroom = true;
                            break;
                        case CANNON:
                            std::cout << "Picked existing CANNON at (" << row << ", " << col << ")\n";

                            ++pieces;
                            RemoveCannon(row, col);
                            DragCannon = true;
                            break;
                        case ENGINE:
                            std::cout << "Picked existing ENGINE at (" << row << ", " << col << ")\n";

                            ++pieces;
                            RemoveEngine(row, col);
                            DragEngine = true;
                            break;
                        case SOLID_BLOCK:
                            std::cout << "Picked existing SOLID BLOCK at (" << row << ", " << col << ")\n";
                            ++pieces;
                            matrix[row][col] = EMPTY;
                            DragBlock = true;
                            break;
                        default: break;
                    } // end switch on cell types
                }
                // otherwise we're within the padding black pixels of the grid
            }
        }

    }

}

void Tema1_editor::OnMouseBtnRelease(CI mouseX, CI mouseY, CI button, CI mods)
{
    if (button != GLFW_MOUSE_BUTTON_RIGHT)
        return;

    // 1. relative mouse position
    CF relativeX = mouseWorldPos.x - (gridX + m_innerPaddingX);
    CF relativeY = mouseWorldPos.y - (gridY + m_innerPaddingY);

    if ((relativeX < 0 || relativeY < 0) && pieces)
    {
        DragMushroom = DragCannon = DragEngine = DragBlock = false;
        return;
    }

    // 2. block with accordingly padding size
    CF blockWidth = squareSize + m_innerPaddingX;
    CF blockHeight = squareSize + m_innerPaddingY;

    CI col = f_to_i(floor(relativeX / blockWidth));
    CI row = f_to_i(floor(relativeY / blockHeight));


    // 3. grid limits
    if (!(col >= 0 && col < numCols && row >= 0 && row < numRows))
    {
        DragMushroom = DragCannon = DragEngine = DragBlock = false;
        return;
    }

    CF xInBlock = fmod(relativeX, blockWidth);
    CF yInBlock = fmod(relativeY, blockHeight);

    // a valid click
    if (xInBlock <= squareSize && yInBlock <= squareSize && matrix[row][col] == EMPTY)
    {
        for (const auto& cannon : cannonsPos)
            if (cannon.second == col and cannon.first <= row)
                return;
        for (const auto& mushroom : mushroomsPos)
            if (abs(mushroom.second - col) <= 1 and mushroom.first <= row)
                return;
        for (const auto& engine : enginesPos)
            if (engine.second == col and engine.first >= row)
                return;
        // --- MUSHROOM ---
        if (DragMushroom)
        {
            if (col > 0 and col < numCols - 1 and
                row > 0 and row < numRows - 1 and
                matrix[row + 1][col - 1] == EMPTY and matrix[row + 1][col] == EMPTY and matrix[row + 1][col + 1] == EMPTY)
            {
                std::cout << "Mushroom la (" << row << ", " << col << ")\n";

                mushroomsPos.emplace_back(row, col);

                matrix[row][col] = MUSHROOM;
                matrix[row + 1][col - 1] = CONTINUITY_BLOCK;
                matrix[row + 1][col]     = CONTINUITY_BLOCK;
                matrix[row + 1][col + 1] = CONTINUITY_BLOCK;

                --pieces;
            }
        }

        // --- CANNON ---
        else if (DragCannon)
        {
            if (row < numRows - 2)
            {
                std::cout << "Cannon la (" << row << ", " << col << ")\n";

                cannonsPos.emplace_back(row, col);

                matrix[row][col]     = CANNON;
                matrix[row + 1][col] = CONTINUITY_BLOCK;
                matrix[row + 2][col] = CONTINUITY_BLOCK;

                --pieces;
            }
        }

        // --- ENGINE ---
        else if (DragEngine)
        {
            std::cout << "Engine la (" << row << ", " << col << ")\n";

            enginesPos.emplace_back(row, col);
            matrix[row][col] = ENGINE;

            --pieces;
        }

        // --- BLOCK simplu ---
        else if (DragBlock)
        {
            std::cout << "Block la (" << row << ", " << col << ")\n";

            matrix[row][col] = SOLID_BLOCK;
            --pieces;
        }
    }

    DragMushroom = false;
    DragCannon  = false;
    DragEngine  = false;
    DragBlock   = false;
}

void Tema1_editor::RemoveMushroom(CI row, CI col)
{
    matrix[row][col] = EMPTY;
    matrix[row+1][col-1] = EMPTY;
    matrix[row+1][col]   = EMPTY;
    matrix[row+1][col+1] = EMPTY;

    mushroomsPos.erase(
        std::remove_if(
            mushroomsPos.begin(),
            mushroomsPos.end(),
            [&](const std::pair<int,int>& p){
                return p.first == row && p.second == col;
            }
        ),
        mushroomsPos.end()
    );

}

void Tema1_editor::RemoveCannon(CI row, CI col)
{
    matrix[row][col] = EMPTY;
    matrix[row+1][col] = EMPTY;
    matrix[row+2][col] = EMPTY;

    cannonsPos.erase(
        std::remove_if(
            cannonsPos.begin(),
            cannonsPos.end(),
            [&](const std::pair<int,int>& p){
                return p.first == row && p.second == col;
            }
        ),
        cannonsPos.end()
    );

}

void Tema1_editor::RemoveEngine(CI row, CI col)
{
    matrix[row][col] = EMPTY;

    enginesPos.erase(
        std::remove_if(
            enginesPos.begin(),
            enginesPos.end(),
            [&](const std::pair<int,int>& p){
                return p.first == row && p.second == col;
            }
        ),
        enginesPos.end()
    );

}

void Tema1_editor::OnMouseMove(CI mouseX, CI mouseY, CI deltaX, CI deltaY)
{
    // Actualizăm constant poziția mouse-ului în coordonate de lume
    mouseWorldPos.x = i_to_f(mouseX);
    mouseWorldPos.y = i_to_f(resolution.y - mouseY);
}