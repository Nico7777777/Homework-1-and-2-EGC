#pragma once

#include <random>

#include "components/simple_scene.h"
#include "../Tema1/Boilerplate.h"
#include "components/text_renderer.h"
#include "lab_m1/Tema1/Boilerplate.h"

using namespace std;
namespace m1
{
    enum Blue_cell {
        EMPTY,
        MUSHROOM,
        CANNON,
        ENGINE,
        SOLID_BLOCK,
        CONTINUITY_BLOCK
    };
    /*
     *  E  CON CON CON  E   --> Design decisions:
     *  E   E   C   E  CON
     *  E   E   E   E  CON  -->
     *  E   E   E   E  CAN
     */
    class Tema1_editor final : public gfxc::SimpleScene
    {
    public:
        static bool CheckCollisionAABB(CF ax, CF ay, CF aW, CF aH, CF bx, CF by, CF bW, CF bH);
        bool CheckStart();
        bool CheckConex();

        void flood_fill(int i, int j);


        Tema1_editor();
        ~Tema1_editor() override;

        void Init() override;

    private:

        void doRedLine(unordered_map<string, Mesh *> &meshes,
            S_ name, vec3 leftBottom) const;
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;
        void OnInputUpdate(float deltaTime, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;

        void RemoveMushroom(int row, int col);

        void RemoveCannon(int row, int col);

        void RemoveEngine(int row, int col);

        vector<vec2> squarePositions, greenSquarePositions;
        vec2 startSquareButton{};

        static constexpr int numRows = 9;
        static constexpr int numCols = 16;
        static constexpr float squareSize = 45.0f;
        static constexpr float totalSquareWidth = numCols * squareSize;
        static constexpr float totalSquareHeight = numRows * squareSize;

        float leftBarWidth, newLinesThickness{}, topBlueBorderY{}, bottomBlueBorderY{}, slotHeight{}, gridPadding;
        Blue_cell matrix[numRows][numCols]{{EMPTY}};
        vector<pair<int, int>> cannonsPos, enginesPos, mushroomsPos;
        bool visited[numRows][numCols]{};
        uint8_t pieces{10};
        bool valid{true};
        ivec2 resolution{};
        Boilerplate& bp;
        gfxc::TextRenderer* textRenderer{};

        float gridY, gridX, m_innerPaddingX, m_innerPaddingY, gridWidth, gridHeight, topBarHeight, borderThickness;
        bool DragMushroom, DragCannon, DragEngine, DragBlock;
        vec2 mushroomIconCorner{}, cannonIconCorner{}, engineIconCorner{}, blockIconCorner{}; // Colțul stânga-jos al iconiței statice
        vec2 mouseWorldPos;        // Poziția mouse-ului în coordonate de lume
        float mushroomIconScale{}, cannonIconScale{}, engineIconScale{}, blockIconScale{};
        float blockIconWidth{}, blockIconHeight{};
    };
}
