#pragma once

#include "helpers.h"
#include "components/simple_scene.h"
#include "components/text_renderer.h"
#include "Terrain.h"
#include "lab_m1/lab5/lab_camera.h"

#define S_ const std::string&

namespace m1
{
    class Tema2 : public gfxc::SimpleScene
    {
    public:
        void RenderScreenRectangle(const vec2& position, const vec2& size, const vec3& color, bool filled);
        void InitStartButton();
        void InitEndScreen();
        void ResetGame();

        // startGameScreen
        bool startGame = false, endGame = false;
        float startPulse = 0.0f;
        vec2 startBtnPos;
        vec2 startBtnSize;
        bool startButtonInitialized = false;

        // endGameScreen
        vec2 endBtnRestartPos, endBtnMainPos, endBtnSize;
        bool endButtonsInitialized = false;
        string endMessage = "YOU WIN!";
        float endPulse = 0.0f;
        float endFade = 0.0f;
        const float endFadeDuration = 0.5;

        float cooldownTime{1.5f}, elapsedTimeToPick{0}, elapsedTimeToDrop{0};
        vector<ResourceType> res{};
        gfxc::TextRenderer* textRenderer;
        int level{1};
        float score{0.0};
        float mapWidth{2.5}, mapHeight{1.3};
        float trainRotationAngle{0.0f};
        int resourceCount{6};

        ivec2 resolution{};
        double elapsedTimeGame{0};
        static constexpr float squareTileSize = 4.5f;
        static constexpr int plateau_width = 43;
        static constexpr int plateau_length = 24;
        TerrainType **game_matrix;
        vector<TerrainTile> rails;

        Tema2();
        ~Tema2() override;

        vector<vector<bool>> railGrid; // railGrid[row][col] == true dacă există șină
        void Init() override;

    private:
        // stare tren
        ivec2 currentGridPos, nextGridPos, direction;
        int currentRailIndex = 0;   // index în vectorul `rails` (rail curent)
        float tileProgress = 0.0f;  // 0.0. . . 1.0 -> cât s-a parcurs pe tile-ul curent (interpolare)
        float trainSpeed = 9.0f;    // unități world / secundă (ajustează după nevoie)
        bool autoMove = false;      // dacă trenul rulează automat

        // helpers
        static vec3 WorldPosFromTile(CV2 &tilePos, float y = 0.5f) ;
        void UpdateAutoMove(float deltaTimeSeconds);

        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderMesh(Mesh *mesh, Shader *shader, const mat4 &modelMatrix) override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;
        vec3 activeColor{};
        vec3 trainPosition{};

    protected:
        float trainYaw, targetYaw, prevYaw;
        void RenderMinimap();
        void RenderSecondaryStation(CV3& position, CV3& wallColor, CV3& color, float scale = 1.0f);
        void RenderPrincipalStation(CV3& position, CV3& wallColor, CV3& color, float scale = 1.0f);
        implemented::Camera *camera;
        implemented::Camera *minimapCamera;
        mat4 projectionMatrix{};
        bool renderCameraTarget;

        // float autoMoveSpeed = 2.0f;
        int autoMoveDirection = 1;
        float fov;
        float zNear;
        float zFar;
        float left, right, bottom, top;
        bool isPerspective;


    };
}