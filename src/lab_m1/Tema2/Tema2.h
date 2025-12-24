#pragma once

#include <random>
#include "components/simple_scene.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "Terrain.h"

#define S_ const std::string&

namespace m1
{
    enum direction {
        LEFT,
        UP,
        RIGHT,
        DOWN,
    };
    class Tema2 : public gfxc::SimpleScene
    {
    public:
        Tema2();
        ~Tema2() override;

        void Init() override;
        int getMapWidth() const;
        int getMapHeight() const;
        // static vector<ivec2> allDirs;

    private:
        // Metodele de bază ale ciclului de viață
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        // Metodele de interacțiune
        void OnInputUpdate(float deltaTime, int mods) override;

        static void OnKeyPress(int key, int action, int mods);
        static void OnKeyRelease(int key, int action, int mods);
        
        // Metode de mouse și fereastră (opțional, dar incluse pentru completitudine)
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        void drawLocomotive();
        static void drawVagon();
        // =========================================

        // 1. Starea Trenului
        vec3 trainPosition{};
        int trainX, trainY;
        float trainRotationAngle;

        // 2. Train Design
        float squareSide, platformWidth, platformHeight;
        float wheelDiameter, bodyBlueHeight, bodyBlueWidth;
        vec3 corner{}, yellow_platform_offset{}, bodyBlue_offset{}, wheel_offset{};
        direction dir{LEFT};

        // 3. Movement and control
        float movementSpeed, rotationSpeed;          // Viteza de rotație (radiani/secundă)
        float trainSpeed = 2.0f, segmentProgress = 0;
        int currentRailIndex = 0;
        bool isAutoMoving = true;

        mat3 modelMatrix{};
        float translateX, translateY;
        float scaleX, scaleY;
        float angularStep;

        // 4. Terrain
        std::vector<Rail> rails;
        std::vector<std::vector<bool>> railMask;

        std::vector<TerrainTile> terrain;
        float tileSize = 30;
        int mapWidth, mapHeight;

        void GenerateTerrain();
        void GenerateRandomRailPath(int startX, int startY);
        ivec2 resolution{};

        mt19937 gen;
        uniform_int_distribution<int> dis;
    };
}