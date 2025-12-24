#include "lab_m1/Tema1/Boilerplate.h"

#include "transform2D.h"
#include "glm/glm.hpp"
#include <string>

#include "ob2D.h"

namespace m1 {
    class Tema1_editor;
}

using namespace m1;

/**
 * @brief Implementarea punctului de acces global al Singleton-ului.
 */
Boilerplate& Boilerplate::GetInstance()
{
    static Boilerplate instance;

    return instance;
}
Mesh* Boilerplate::CreateEngineBlock(S_ name, CV3 leftBottomCorner, CF scale,
                                CV3 colorBlock, CV3 colorFlame, const bool fill)
{

    CV3 corner = leftBottomCorner;// + offset;
    // --- SFÂRȘIT MODIFICARE ---

    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;
    unsigned int startIndex = 0;

    // Definim dimensiunile
    CF blockWidth = scale * 0.71f;
    CF blockHeight = scale * 0.45f;
    CF flameHeight = scale * 0.4f;

    CF totalWidth = blockWidth;

    // --- 1. Blocul de sus (Dreptunghi) ---
    {
        CF totalHeight = blockHeight + flameHeight;
        // in sus de la corner

        glm::vec3 v0 = corner + glm::vec3(0, totalHeight, 0);          // Top-Left
        glm::vec3 v1 = corner + glm::vec3(totalWidth, totalHeight, 0); // Top-Right
        glm::vec3 v2 = corner + glm::vec3(totalWidth, flameHeight, 0); // Bottom-Right
        glm::vec3 v3 = corner + glm::vec3(0, flameHeight, 0);          // Bottom-Left

        // Adăugăm vârfurile în listă
        vertices.emplace_back(v0, colorBlock); // index 0
        vertices.emplace_back(v1, colorBlock); // index 1
        vertices.emplace_back(v2, colorBlock); // index 2
        vertices.emplace_back(v3, colorBlock); // index 3

        // adaug indexi
        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 3);

        startIndex = vertices.size(); // startIndex este acum 4
    }

    // --- 2. Flame
    {

        glm::vec3 v_tl = corner + glm::vec3(0, flameHeight, 0);
        glm::vec3 v_tr = corner + glm::vec3(totalWidth, flameHeight, 0);

        // Y = 0.3 * flameHeight (relative to bottom)
        glm::vec3 v4 = corner + glm::vec3(totalWidth, flameHeight * 0.3f, 0);
        // Y = 0.6 * flameHeight (relative to bottom)
        glm::vec3 v5 = corner + glm::vec3(totalWidth * 0.8f, flameHeight * 0.6f, 0);
        // Y = 0 (punctul cel mai de jos)
        glm::vec3 v6 = corner + glm::vec3(totalWidth / 2, 0, 0);
        // Y = 0.6 * flameHeight
        glm::vec3 v7 = corner + glm::vec3(totalWidth * 0.2f, flameHeight * 0.6f, 0);
        // Y = 0.3 * flameHeight
        glm::vec3 v8 = corner + glm::vec3(0, flameHeight * 0.3f, 0);

        vertices.emplace_back(v_tl, colorFlame); // index 4 (startIndex)
        vertices.emplace_back(v_tr, colorFlame); // index 5
        vertices.emplace_back(v4, colorFlame);   // index 6
        vertices.emplace_back(v5, colorFlame);   // index 7
        vertices.emplace_back(v6, colorFlame);   // index 8
        vertices.emplace_back(v7, colorFlame);   // index 9
        vertices.emplace_back(v8, colorFlame);   // index 10


        indices.push_back(startIndex);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);

        indices.push_back(startIndex);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 3);

        indices.push_back(startIndex);
        indices.push_back(startIndex + 3);
        indices.push_back(startIndex + 4);

        indices.push_back(startIndex);
        indices.push_back(startIndex + 4);
        indices.push_back(startIndex + 5);

        indices.push_back(startIndex);
        indices.push_back(startIndex + 5);
        indices.push_back(startIndex + 6);
    }

    // --- 3. Crearea meșei finale ---
    const auto engineBlock = new Mesh(name);
    if (!fill)
        engineBlock->SetDrawMode(GL_LINE_LOOP);

    engineBlock->InitFromData(vertices, indices);
    return engineBlock;
}

glm::mat3 Boilerplate::UpdateBallState(glm::vec2 &position, CV2 &direction, CF speed, CF deltaTime)
{
    position += direction * speed * deltaTime;
    auto modelMatrix = glm::mat3(1);
    modelMatrix *= transform2D::Translate(position.x, position.y);

    return modelMatrix;
}
void Boilerplate::DoDashedLine(std::unordered_map<std::string, Mesh *> &meshes, CV2 resolution) {
    CF startX = resolution.x / 2.0f - width / 2.0f;

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(glm::vec3(0, 0, 0), GRAY),
        VertexFormat(glm::vec3(width, 0, 0), GRAY),
        VertexFormat(glm::vec3(width, height, 0), GRAY),
        VertexFormat(glm::vec3(0, height, 0), GRAY)
    };
    const std::vector<unsigned int> indices = { 0, 1, 2, 3, 0, 2 };

    for (int i = 0; i < num_rects; i++)
    {
        std::string name = "rect" + std::to_string(i + 1);
        meshes[name] = new Mesh(name);
        meshes[name]->InitFromData(vertices, indices);
    }

    rect_positions.clear();
    for (int i = 0; i < num_rects; i++)
    {
        constexpr float startY = 20.0f;
        float y = startY + i_to_f(i) * (height + spacing);
        rect_positions.emplace_back(startX, y);
    }
}

glm::mat3 Boilerplate::GetPlayerModelMatrix(CF y1, const bool is_2) const {
    auto modelMatrix = glm::mat3(1);
    modelMatrix *= transform2D::Translate(is_2 ? player2_X : player1_X, y1);
    return modelMatrix;
}

void Boilerplate::CreateRectangleMeshMirrored(
    unordered_map<string, Mesh*>& meshes,
    const vector<unsigned int>& indices, S_ name,
    CV3 corner, CF width_, CF height_, CV3 color)
{
    // rectangle grows left instead of right
    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(-width_, 0, 0), color),
        VertexFormat(corner + glm::vec3(-width_, height_, 0), color),
        VertexFormat(corner + glm::vec3(0, height_, 0), color)
    };

    const auto rectMesh = new Mesh(name);
    rectMesh->InitFromData(vertices, indices);
    meshes[name] = rectMesh;
}

/**
 * @brief Implementation for creating rectangle mesh.
 */
void Boilerplate::CreateRectangleMesh(
    unordered_map<string, Mesh*>& meshes,
    const vector<unsigned int>& indices, S_ name,
    CV3 corner, CF width_, CF height_, CV3 color)
{

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(width_, 0, 0), color),
        VertexFormat(corner + glm::vec3(width_, height_, 0), color),
        VertexFormat(corner + glm::vec3(0, height_, 0), color)
    };

    const auto rectMesh = new Mesh(name);
    rectMesh->InitFromData(vertices, indices);

    meshes[name] = rectMesh;
}
bool Boilerplate::verificaColiziune(CF ax, CF ay, CF aLatime, CF aInaltime,
                                    CF bx, CF by, CF bLatime, CF bInaltime)
{

    // A este la stânga lui B
    if (ax + aLatime < bx) return false;
    // A este la dreapta lui B
    if (ax > bx + bLatime) return false;
    // A este deasupra lui B
    if (ay + aInaltime < by) return false;
    // A este sub B
    if (ay > by + bInaltime) return false;

    return true;
}
Mesh* Boilerplate::CreateCannon(S_ name, CV3& leftBottomCorner, CF scale,
                                  CV3& baseColor, CV3& cannonColor, bool fill)
{
    // =================================== 1. Inițializare (ca la Mushroom) ===================================
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;
    CV3 corner = leftBottomCorner; // Folosim 'corner' ca punct de referință

    // Definirea dimensiunilor (luate din codul tău)
    CF baseWidth = scale * 0.89f;
    CF baseHeight = scale * 0.23f;
    CF cannonBodyWidth = scale * 0.55f;
    CF cannonBodyHeight = scale * 1.68f;
    CF semiCircleRadius = baseWidth / 2.0f;

    // Va ține minte de la ce index începem să adăugăm indecși pentru fiecare componentă
    unsigned int startIndex = 0;

    // =================================== 2. BAZA (Dreptunghi) ===================================
    {
        CV3 v0 = corner; // Stânga-jos
        CV3 v1 = corner + glm::vec3(baseWidth, 0, 0); // Dreapta-jos
        CV3 v2 = corner + glm::vec3(baseWidth, baseHeight, 0); // Dreapta-sus
        CV3 v3 = corner + glm::vec3(0, baseHeight, 0); // Stânga-sus

        // Adăugăm vârfurile în listă
        vertices.emplace_back(v0, baseColor); // index 0
        vertices.emplace_back(v1, baseColor); // index 1
        vertices.emplace_back(v2, baseColor); // index 2
        vertices.emplace_back(v3, baseColor); // index 3

        // Adăugăm indecșii pentru a forma 2 triunghiuri
        for (const auto& i : {0, 1, 2, 0, 2, 3})
            indices.push_back(startIndex + i);

        // Actualizăm startIndex pentru următoarea componentă
        startIndex = vertices.size(); // Acum startIndex va fi 4
    }

    // =================================== 3. SEMICERC (exact ca la pălăria ciupercii) ===================================
    {
        constexpr int segments = 20; // Mai puține segmente decât la ciupercă, e suficient
        CF angleStep = glm::pi<float>() / segments;

        // Centrul semicercului (conform codului tău)
        CV3 semiCircleCenter = corner + glm::vec3(baseWidth / 2.0f, baseHeight, 0);

        // Adăugăm vârful central
        vertices.emplace_back(semiCircleCenter, baseColor); // index 4 (noul startIndex)

        // Adăugăm vârfurile de pe arcul de cerc
        for (int i = 0; i <= segments; i++) {
            CF angle = glm::pi<float>() - i_to_f(i) * angleStep; // De la 180 la 0 grade
            CF x = cos(angle) * semiCircleRadius;
            CF y = sin(angle) * semiCircleRadius;
            vertices.emplace_back(semiCircleCenter + glm::vec3(x, y, 0), baseColor);
        }

        // Adăugăm indecșii pentru triunghiurile semicercului
        // (exact ca la ciupercă)
        for (int i = 1; i <= segments; i++) {
            indices.push_back(startIndex);          // Centrul (index 4)
            indices.push_back(startIndex + i);      // Vârful curent de pe arc
            indices.push_back(startIndex + i + 1);  // Vârful următor de pe arc
        }

        startIndex = vertices.size();
    }

    // =================================== 4. CORPUL TUNULUI (Dreptunghi) ===================================
    {
        // Colțul de start al corpului tunului (conform codului tău)
        CV3 cannonBodyCorner = glm::vec3(
            corner.x + (baseWidth - cannonBodyWidth) / 2.0f,
            corner.y + baseHeight + semiCircleRadius * 0.2f, // Suprapunere intenționată
            0
        );

        // Calculăm cele 4 colțuri
        glm::vec3 v0 = cannonBodyCorner;
        glm::vec3 v1 = cannonBodyCorner + glm::vec3(cannonBodyWidth, 0, 0);
        glm::vec3 v2 = cannonBodyCorner + glm::vec3(cannonBodyWidth, cannonBodyHeight, 0);
        glm::vec3 v3 = cannonBodyCorner + glm::vec3(0, cannonBodyHeight, 0);

        // Adăugăm vârfurile
        vertices.emplace_back(v0, cannonColor);
        vertices.emplace_back(v1, cannonColor);
        vertices.emplace_back(v2, cannonColor);
        vertices.emplace_back(v3, cannonColor);

        // Adăugăm indecșii
        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 1);
        indices.push_back(startIndex + 2);

        indices.push_back(startIndex + 0);
        indices.push_back(startIndex + 2);
        indices.push_back(startIndex + 3);

        // Nu mai e nevoie să actualizăm startIndex, e ultima componentă
    }

    // =================================== 5. Crearea Meșei Finale (ca la Mushroom) ===================================
    const auto cannon = new Mesh(name);
    if (!fill)
        cannon->SetDrawMode(GL_LINE_LOOP);

    // Inițializăm meșa o singură dată cu TOATE vârfurile și TOȚI indecșii
    cannon->InitFromData(vertices, indices);
    return cannon;
}
Mesh* Boilerplate::CreateMushroom(const std::string& name, CV3 leftBottomCorner,
                           CF scale, CV3 colorCap, CV3 colorStem, const bool fill)
{
    CF offsetX = 0.2f * scale;  // Deplasare spre dreapta (X pozitiv)
    CF offsetY = -0.2f * scale; // Deplasare în jos (Y negativ)
    CV3 offset = glm::vec3(offsetX, offsetY, 0.0f);

    CV3 corner = leftBottomCorner + offset;
    std::vector<VertexFormat> vertices;

    CF stemWidth = 0.8f * scale;
    CF stemHeight = 0.7f * scale;
    CF capRadiusX = 1.15f * scale;
    CF capRadiusY = 0.75f * scale;

    // --- STEM (tulpina) ---
    vertices.emplace_back(corner + glm::vec3(-stemWidth / 2, 0, 0), colorStem);
    vertices.emplace_back(corner + glm::vec3(stemWidth / 2, 0, 0), colorStem);
    vertices.emplace_back(corner + glm::vec3(stemWidth / 2, stemHeight, 0), colorStem);
    vertices.emplace_back(corner + glm::vec3(-stemWidth / 2, stemHeight, 0), colorStem);

    std::vector<unsigned int> indices = {0, 1, 2, 0, 2, 3};

    // --- CAP (pălăria) ---
    constexpr int segments = 40;
    CF angleStep = glm::pi<float>() / segments;

    // centrul de la baza pălăriei
    CV3 centerCap = corner + glm::vec3(0, stemHeight, 0);
    const unsigned long startIndex = vertices.size();

    vertices.emplace_back(centerCap, colorCap); // centru semicerc

    for (int i = 0; i <= segments; i++) {
        CF angle = glm::pi<float>() - i_to_f(i) * angleStep;
        CF x = cos(angle) * capRadiusX;
        CF y = sin(angle) * capRadiusY;
        vertices.emplace_back(centerCap + glm::vec3(x, y, 0), colorCap);
    }

    for (int i = 1; i <= segments; i++) {
        indices.push_back(startIndex);
        indices.push_back(startIndex + i);
        indices.push_back(startIndex + i + 1);
    }

    const auto mushroom = new Mesh(name);
    if (!fill)
        mushroom->SetDrawMode(GL_LINE_LOOP);

    mushroom->InitFromData(vertices, indices);
    return mushroom;
}