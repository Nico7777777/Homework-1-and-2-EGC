#pragma once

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
        static constexpr float squareSize = 4.5f;
        static constexpr int plateau_width = 20;
        static constexpr int plateau_length = 35;
        TerrainType **game_matrix;
        vector<TerrainTile> rails;

        Tema2();
        ~Tema2() override;

        void Init() override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderMesh(Mesh *mesh, Shader *shader, const glm::mat4 &modelMatrix) override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;
        vec3 activeColor;
        vec3 trainPosition;

    protected:
        implemented::Camera *camera;
        mat4 projectionMatrix;
        bool renderCameraTarget;

        float fov;
        float zNear;
        float zFar;
        float left, right, bottom, top;
        bool isPerspective;


    };
}