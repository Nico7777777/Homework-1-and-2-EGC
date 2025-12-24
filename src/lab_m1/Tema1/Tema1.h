#pragma once

#include <random>

#include "components/simple_scene.h"
#include "lab_m1/Tema1/Boilerplate.h"
#include "components/text_renderer.h"

using namespace std;
namespace m1
{
    struct Particle {
        glm::vec2 position;
        glm::vec2 velocity;
        float lifetime;
        bool active;
    };
    class Tema1 final : public gfxc::SimpleScene
    {
    public:
        static bool CheckCollisionAABB(CF ax, CF ay, CF aW, CF aH, CF bx, CF by, CF bW, CF bH);
        void SpawnParticles(glm::vec2 origin);
        void ResetBall();

        Tema1();
        ~Tema1() override;

        void Init() override;

    private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;
        void OnInputUpdate(CF deltaTime, int mods) override;

        std::vector<glm::vec2> rect_positions;
        glm::vec2 ballDirection{}, ballPosition{};
        glm::ivec2 resolution{};
        std::vector<Particle> particles;

        float rectY_1{}, rectY_2{};          // poziția verticală a dreptunghiului
        float rectSpeed_1{}, rectSpeed_2{};      // viteza de mișcare
        float ball_x{}, ball_y{}, ballSpeed{}, ballAcceleration;
        float m_ballSize, m_paddleWidth, m_paddleHeight, m_bounceAngleFactor,
                m_paddleLeftX, m_paddleRightX;
        uint8_t player1_score{}, player2_score{};
        uniform_real_distribution<float> angle_dis;
        uniform_int_distribution<> dis;
        mt19937 gen;
        Boilerplate& bp;
        gfxc::TextRenderer* textRenderer;
    };
}
