#pragma once

#include "forest_components.h"
#include "components/simple_scene.h"
#include "components/transform.h"


namespace m1
{
    class Tema3 : public gfxc::SimpleScene
    {
     public:
        Tema3();
        ~Tema3() override;
        void RenderTree(glm::vec3 position);
        void RenderWatchTower(glm::vec3 position, glm::vec3 color);
        void Init() override;

     private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderSimpleMesh(const Mesh *mesh, const Shader *shader,
            const glm::mat4 &modelMatrix, const glm::vec3 &color = glm::vec3(1)) const;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

        std::unordered_map<std::string, Texture2D*> mapTextures;
        glm::vec3 lightPosition{};
        glm::vec3 lightDirection{};
        Firefly fireflies[9];
        SpotLight spotLights[3];


        glm::vec3 lightPositions[9]{};
        glm::vec3 lightDirections[9]{};

        int materialShininess;
        float materialKd;
        float materialKs;

        pair<float, float> treesPos[15][15];

        
        int type;
        float cut_off;
    };
}   // namespace m1
