#pragma once

#include <random>
#include <stack>

#include "components/simple_scene.h"
#include "components/text_renderer.h"
#include "Terrain.h"
#include "lab_m1/Tema2_3D/lab_camera.h"

#define S_ const std::string&

namespace m1
{
    enum TrainDir {
        DIR_RIGHT,
        DIR_LEFT,
        DIR_UP,
        DIR_DOWN
    };

    static TrainDir currentDir = DIR_RIGHT; // default

    enum ResourceType {
        WOOD,
        GRAINS,
        ROCK
    };

    class Tema2 : public gfxc::SimpleScene
    {
    public:
        Tema2();
        ~Tema2() override;

        void CreateResourceBarMesh();

        void Init() override;

        void CreateStationMeshes();

        static int getMapWidth();
        static int getMapHeight() ;
        // static vector<ivec2> allDirs;
        float deplasareX{0}, deplasareY{0};
        Mesh* GetMesh(const std::string& name) {
            if (meshes.contains(name))
                return meshes[name];
            return nullptr;
        }

        Shader* GetShader(const std::string& name) {
            if (shaders.contains(name))
                return shaders[name];
            return nullptr;
        }
        void RenderMeshEx(S_ meshName, S_ shaderName, const mat3& modelMatrix_) {
            RenderMesh2D(meshes[meshName], shaders[shaderName], modelMatrix_);
        }

    // private:
        void RenderGameOverScreen() const;

        void UpdateSelectPath(float dt);

        void FrameStart() override;

        void RenderMinimapSplit(int xOffset, float deltaTimeSeconds);

        void RenderSelectedPath();

        void RenderResumeButton();

        void Update(float deltaTimeSeconds) override;

        void UpdateGame(float deltaTimeSeconds);

        void FrameEnd() override;

        // Metodele de interacțiune
        void OnInputUpdate(float deltaTime, int mods) override;

        
        // Metode de mouse și fereastră (opțional, dar incluse pentru completitudine)
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        void drawLocomotive();
        void drawLocomotiveBack();
        // void drawLocomotiveFront();
        static void drawVagon();
        void RenderMinimap();

        // ==================================== 1. Train State ====================================
        float elapsedTime{0};
        vec3 trainPosition{};
        static ivec2 currentGridPos, nextGridPos;
        static int trainX, trainY;
        float trainRotationAngle{0};
        ivec2 direction{};

        // ==================================== 2. Train Design ====================================
        float squareSide{}, platformWidth{}, platformHeight{};
        float wheelDiameter{}, bodyBlueHeight{}, bodyBlueWidth{}, pinkDotSide{};
        vec3 corner{}, yellow_platform_offset{}, bodyBlue_offset{}, wheel_offset{};

        // ==================================== 3. Movement and control ====================================
        float movementSpeed;          // Viteza de rotație (radiani/secundă)
        static float segmentProgress;
        static bool isAutoMoving;

        // ==================================== 4. T-R-S operations ====================================
        mat3 modelMatrix{};
        float translateX, translateY;
        float scaleX, scaleY;

        // ==================================== 5. Terrain ====================================
        static vector<vector<bool>> railMask;
        vector<TerrainTile> terrain;
        static int mapWidth, mapHeight;
        static vector<Rail> rails;
        float tileSize = 12;

        void GenerateTerrain();
        void GenerateRandomRailPath(int startX, int startY) const;
        ivec2 resolution{};

        // ==================================== 6. Random Generation ====================================
        mt19937 gen;
        uniform_int_distribution<> dis;
        gfxc::TextRenderer* textRenderer;

        // ======================== 7.
        friend void initializeTrainDrawParams(Tema2& t);

        // ======================== 8. Advanced Design Implementation Details
        static bool isSplitScreen;
        static float hKeyCooldown;
        static float H_COOLDOWN_MAX;

        // ======================== 9. Resource Collecting ====================
        vector<ResourceType> res{};
        int quantity{0};
        static float secStationTimer, mainStationTimer;
        bool isAtStation{false};
        float score{0.0};
        int level{1};
    protected:
        implemented::Camera* camera;
        mat4 projectionMatrix;
        bool renderCameraTarget;

        float fov;
        float zNear, zFar, left, right, bottom, top;
        bool isPerspective;

    private:
        std::vector<std::vector<bool>> pathMask;

        void RenderEntireScene(int xOffset, int viewWidth, float deltaTimeSeconds);
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;

    };
}