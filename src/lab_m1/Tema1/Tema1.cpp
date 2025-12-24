#include "lab_m1/Tema1/Tema1.h"

#include <iostream>
#include <iomanip>
#include <random>
#include <vector>

#include "ob2D.h"
#include "transform2D.h"
#include "components/text_renderer.h"
#include "lab_m1/Tema1/Boilerplate.h"

using namespace std;
using namespace m1;

bool Tema1::CheckCollisionAABB(CF ax, CF ay, CF aW, CF aH,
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
void Tema1::SpawnParticles(const glm::vec2 origin) {
    constexpr int count = 5;

    for (int i = 0; i < count; i++) {
        constexpr float speed = 300.0f;
        CF angle = glm::radians(i_to_f(dis(gen) % 360));
        CV2 dir = glm::vec2(cos(angle), sin(angle));

        particles[i].position = origin;
        particles[i].velocity = dir * speed;
        particles[i].lifetime = 0.4f;
        particles[i].active = true;
    }
}
void Tema1::ResetBall()
{
    ballSpeed = 120.0f;
    ballAcceleration = 1.001f;

    ballPosition = glm::vec2(resolution.x / 2 - 5, resolution.y / 2);
    float baseAngleDegrees = angle_dis(gen);

    if (dis(gen) % 2 == 1)
        baseAngleDegrees += 180.0f;

    CF angle = static_cast<float>(baseAngleDegrees * (M_PI / 180.0f));

    ballDirection = glm::vec2(cos(angle), sin(angle));
}

Tema1::Tema1() : gen(std::random_device{}() + 13), bp(Boilerplate::GetInstance()) {
    // Set camera in 2D orthographic mode
    resolution = window->GetResolution(); // 1280 x 720
    ballPosition = glm::vec2(resolution.x / 2 - 5, resolution.y / 2);

    m_ballSize = 20.0f;
    m_paddleWidth = 20.0f;
    m_paddleHeight = 120.0f;
    m_bounceAngleFactor = 2.5f;


    m_paddleLeftX = 100.0f;
    m_paddleRightX = 1150.0f; // Sau (resolution.x - m_paddleLeftX - m_paddleWidth)

    ballAcceleration = 1.001f;
    std::random_device rd;
    gen = mt19937(13 + rd());
    dis = uniform_int_distribution<>(0, INT_MAX);

    constexpr float maxSpreadAngleDegrees = 45.0f;
    angle_dis = uniform_real_distribution<float>(-maxSpreadAngleDegrees, maxSpreadAngleDegrees);

    // 3. Generează unghiul de bază (va fi, de ex., -20.5°, 15.2°, 44.9° etc.)
    float baseAngleDegrees = angle_dis(gen);

    // 4. Folosește distribuția ta 'dis' pentru a alege 0 (dreapta) sau 1 (stânga)
    if (dis(gen) % 2 == 1) {
        // 50% șansă: mergi la stânga. Adaugă 180 de grade.
        baseAngleDegrees += 180.0f;
    }

    // 5. Acum convertește unghiul final (în grade) în radiani
    CF angle = static_cast<float>(baseAngleDegrees * (M_PI / 180.0f));

    // --- Sfârșitul secțiunii noi ---

    // Această linie rămâne la fel
    ballDirection = glm::vec2(cos(angle), sin(angle));
    ballSpeed = 120.0f;

    textRenderer = new gfxc::TextRenderer(
        window->props.selfDir, // Acesta este 'selfDir'
        resolution.x, // Acesta este 'width'
        resolution.y // Acesta este 'height'
    );
    textRenderer->Load(
        "assets/fonts/Hack-Bold.ttf",
        28);

};
Tema1::~Tema1() = default;


void Tema1::Init() {
    const auto camera = GetSceneCamera();
    camera->SetOrthographic(0, i_to_f(resolution.x), 0,
                        i_to_f(resolution.y), 0.01f, 400);
    camera->SetPosition(glm::vec3(0, 0, 50));
    camera->SetRotation(glm::vec3(0));
    camera->Update();
    GetCameraInput()->SetActive(false);

    const std::vector<unsigned int> indices = { 0, 1, 2, 3, 0, 2 };

    bp.DoDashedLine(meshes, resolution);
    // rectY_1 = resolution.y / 2.0f; // la mijloc pe verticală
    // rectSpeed_1 = 200.0f; // pixeli pe secundă
    // rectY_2 = resolution.y / 2.0f;
    // rectSpeed_2 = 200.0f;

    // 3. Calculează pozițiile Y inițiale (CENTRAt)
    rectY_1 = (i_to_f(resolution.y) / 2.0f) - (m_paddleHeight / 2.0f);
    rectY_2 = (i_to_f(resolution.y) / 2.0f) - (m_paddleHeight / 2.0f);

    rectSpeed_1 = 400.0f; // Am mărit-o puțin
    rectSpeed_2 = 400.0f;

    // 5. Reinitialize the Ball() if game finished
    ResetBall();


    // =================================== PLAYERS ===================================
    // GREEN rectangle
    const auto corner_local = glm::vec3(10, 0, 0);
    constexpr float main_width = 30, main_height = 150;

    // =============================== PADDLES ==========================================
    Boilerplate::CreateRectangleMeshMirrored(
        this->meshes, indices, "rect_left",
        corner_local, main_width, main_height, GREEN
    );

    // 2. Right (red)
    Boilerplate::CreateRectangleMesh(
        this->meshes, indices, "rect_right",
        corner_local, main_width, main_height, RED
    );

    // =================================== BALL ===================================
    CV3 ball_center = glm::vec3(0, 0, 0);
    meshes["ball"] = ob2D::CreateCircle("ball", ball_center, 20, BLUE, true);


    CV3 box_corner = glm::vec3(0.5, 0.5, 0);
   meshes["box"] = ob2D::CreateRectangle("box", box_corner,
       WHITE, 1200.0f, 650.0f);

    // ================================ EFFECT PARTICLES ==============================
    meshes["particle"] = ob2D::CreateCircle("particle", glm::vec3(0,0,0), 3, GRAY, true);
    particles.resize(20);
}

void Tema1::FrameStart()
{
    glClearColor(0, 0, 0, 1);  // fundal negru
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glViewport(0, 0, resolution.x, resolution.y);
}


void Tema1::Update(CF deltaTimeSeconds)
{

    for (auto &p : particles)
    {
        if (!p.active) continue;

        p.position += p.velocity * deltaTimeSeconds;
        p.lifetime -= deltaTimeSeconds;

        if (p.lifetime <= 0.0f)
            p.active = false;

        auto m = glm::mat3(1);
        m *= transform2D::Translate(p.position.x, p.position.y);
        RenderMesh2D(meshes["particle"], shaders["VertexColor"], m);

    }

    // ================================ BILA DE JOC ================================
    ballSpeed *= ballAcceleration;
    ballPosition += ballDirection * ballSpeed * deltaTimeSeconds;


// ================================================ COLLISION W. LEFT PADDLE =========================================
    // 1. Coliziune cu Paleta Stânga
    const bool collLeft = CheckCollisionAABB(
        ballPosition.x, ballPosition.y, m_ballSize, m_ballSize,   // Bila
        m_paddleLeftX, rectY_1, m_paddleWidth, m_paddleHeight      // Paleta Stânga
    );

    if (collLeft && ballDirection.x < 0) {
        ballPosition.x = m_paddleLeftX + m_paddleWidth;

        // =============================== PHYSICAL CHANGE ===============================
        // Center of paddle and ball
        CF paddleCenterY = rectY_1 + m_paddleHeight / 2.0f;
        CF ballCenterY = ballPosition.y + m_ballSize / 2.0f;
        CF maxBounceAngle = glm::radians(75.0f);

        float unghi = (ballCenterY - paddleCenterY) / (m_paddleHeight / 2.0f);

        unghi = unghi * maxBounceAngle;

        ballDirection.x = cos(unghi);
        ballDirection.y = sin(unghi);

        SpawnParticles(glm::vec2(ballPosition.x, ballPosition.y));
    }

// ================================================ COLLISION W. RIGHT PADDLE ========================================
    const bool collRight = CheckCollisionAABB(
        ballPosition.x, ballPosition.y, m_ballSize, m_ballSize,  // Bila
        m_paddleRightX, rectY_2, m_paddleWidth, m_paddleHeight   // Paleta Dreapta
    );

    if (collRight and ballDirection.x > 0) {
        ballPosition.x = m_paddleRightX - m_ballSize;

        // =============================== PHYSICAL CHANGE ===============================
        CF paddleCenterY = rectY_2 + m_paddleHeight / 2.0f;
        CF ballCenterY = ballPosition.y + m_ballSize / 2.0f;
        CF maxBounceAngle = glm::radians(45.0f);

        float unghi = (ballCenterY - paddleCenterY) / (m_paddleHeight / 2.0f);
        unghi = unghi * maxBounceAngle;

        ballDirection.x = -cos(unghi);
        ballDirection.y = sin(unghi);

        SpawnParticles(glm::vec2(ballPosition.x, ballPosition.y));
    }

// ========================================== COLLISION W. WALLS =====================================================
    if (ballPosition.y <= 20 + m_ballSize) {
        ballPosition.y = 20 + m_ballSize; // correction
        ballDirection.y = -ballDirection.y; // bounce
    }
    else if (ballPosition.y + m_ballSize >= 680) {
        ballPosition.y = 680 - m_ballSize; // correction
        ballDirection.y = -ballDirection.y; // bounce
    }

    // ================================ SCORE CHECK ================================
    if (ballPosition.x <= 20) {
        player2_score += 1;
        ResetBall();
    }
    else if (ballPosition.x + m_ballSize >= 1250.0f) {
        player1_score += 1;
        ResetBall();
    }

    glm::mat3 modelMatrix = Boilerplate::UpdateBallState(ballPosition, ballDirection, ballSpeed, deltaTimeSeconds);
    RenderMesh2D(meshes["ball"], shaders["VertexColor"], modelMatrix);

    // ================================ PERSONAJELE ================================
    const auto modelMatrix1 = bp.GetPlayerModelMatrix(rectY_1);
    // 2. Randează folosind resursele LUI TEMA1 (this->meshes etc.)
    RenderMesh2D(meshes["rect_left"], shaders["VertexColor"], modelMatrix1);

    // 3. Repetă pentru jucătorul 2
    const auto modelMatrix2 = bp.GetPlayerModelMatrix(rectY_2, true);
    RenderMesh2D(meshes["rect_right"], shaders["VertexColor"], modelMatrix2);

    // ================================ LINIUTELE COLORATE ================================
    for (int i = 0; i < bp.rect_positions.size(); i++)
    {
        modelMatrix = glm::mat3(1);
        modelMatrix *= transform2D::Translate(bp.rect_positions[i].x, bp.rect_positions[i].y);
        RenderMesh2D(meshes["rect" + std::to_string(i + 1)], shaders["VertexColor"], modelMatrix);
    }


    CV2 boxPosition = glm::vec2(50.0f, 20.0f);
    modelMatrix = glm::mat3(1); // Matricea identitate
    modelMatrix *= transform2D::Translate(boxPosition.x, boxPosition.y);
    // 3. Randează mesh-ul
    RenderMesh2D(meshes["box"], shaders["VertexColor"], modelMatrix);
}


void Tema1::FrameEnd()
{

    const std::string score_text = "Score: " + std::to_string(player1_score) + " - " + std::to_string(player2_score);

    textRenderer->RenderText(
        score_text,           // Textul de afișat
        i_to_f(resolution.x) / 2.0f - 100.0f, // Poziția X (ex: centrat, cu un offset)
        30.0f,                // Poziția Y (30px de SUS)
        1.0f,                 // Scala (1.0f = mărime normală)
        glm::vec3(1, 1, 1)    // Culoarea (Alb)
    );

    // Poți să-l apelezi de mai multe ori
    textRenderer->RenderText(
        "Player 1",
        60.0f,                // 50px de la stânga
        i_to_f(resolution.y) - 50.0f, // 50px de la JOS
        0.8f,                 // Scala (mai mic)
        GREEN    // Culoarea (Verde)
    );

    textRenderer->RenderText(
        "Player 2",
        i_to_f(resolution.x) - 150.0f,
        i_to_f(resolution.y) - 50.0f,
        0.8f,
        RED
    );
}


void Tema1::OnInputUpdate(CF deltaTime, int mods)
{
    if (window->KeyHold(GLFW_KEY_W))
        rectY_1 += rectSpeed_1 * deltaTime;
    if (window->KeyHold(GLFW_KEY_S))
        rectY_1 -= rectSpeed_1 * deltaTime;

    if (window->KeyHold(GLFW_KEY_UP))
        rectY_2 += rectSpeed_2 * deltaTime;
    if (window->KeyHold(GLFW_KEY_DOWN))
        rectY_2 -= rectSpeed_2 * deltaTime;


    rectY_1 = glm::clamp(rectY_1, 20.0f, 520.0f);
    rectY_2 = glm::clamp(rectY_2, 20.0f, 520.0f);
}
