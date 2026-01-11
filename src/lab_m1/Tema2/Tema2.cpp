#include "lab_m1/Tema2/Tema2.h"
#include "lab_m1/lab5/lab_camera.h"
#include <vector>
#include <string>
#include <iostream>

#include "lab_m1/Tema1/Boilerplate.h"

using namespace std;
using namespace m1;

Tema2::Tema2()
{
    camera = new implemented::Camera();
    // Parametri proiecție
    left = -5.0f;   right = 5.0f;
    bottom = -5.0f; top = 5.0f;
    zNear = 0.01f;  zFar = 200.0f;
    fov = 60.0f;

    renderCameraTarget = false;

    isPerspective = true;
    projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
}

Tema2::~Tema2()
{
}

void Tema2::Init()
{
    zFar = 1000.0f;
    projectionMatrix = perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);

    camera->Set(vec3(0, 2, 6), vec3(0, 1, 0), vec3(0, 1, 0));

    {
        const auto mesh = new Mesh("box");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "box.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    {
        const auto mesh = new Mesh("sphere");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "sphere.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }
    {
        const auto shader = new Shader("TrainShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }


}

void Tema2::FrameStart()
{
    glClearColor(0.4f, 0.7f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}

void Tema2::Update(float deltaTimeSeconds)
{

    constexpr float squareSize = 2.0f;
    constexpr int width = 20;  // număr pătrățele pe lățime (X)
    constexpr int length = 35; // număr pătrățele pe lungime (Z)

    for (int i = 0; i < width;
        i++) {
        for (int j = 0; j < length; j++) {

            // Calculăm culoarea: poți folosi o singură culoare sau un model de șah
            if ((i + j) % 2 == 0) {
                this->activeColor = vec3(0.0f, 0.5f, 0.0f); // Verde închis
            } else {
                this->activeColor = vec3(0.0f, 0.6f, 0.1f); // Verde mai deschis
            }

            auto modelMatrix = mat4(1);

            // Calculăm poziția fiecărui pătrățel
            // Scădem jumătate din dimensiunea totală pentru a centra platoul sub tren
            CF xPos = (i - width / 2.0f) * squareSize;
            CF zPos = (j - length / 2.0f) * squareSize;

            modelMatrix = translate(modelMatrix, vec3(xPos, -0.01f, zPos));
            modelMatrix = scale(modelMatrix, vec3(squareSize, 0.01f, squareSize));

            RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
        }
    }

    // ================================== 1. YELLOW DECK ==================================
    {
        this->activeColor = YELLOW;
        mat4 modelMatrix = translate(mat4(1), trainPosition);

        modelMatrix = translate(modelMatrix, vec3(0, 0.6f, 0));
        modelMatrix = scale(modelMatrix, vec3(4.0f, 0.2f, 1.5f));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
    // ================================== 2. GREEN CABIN ==================================
    {
        this->activeColor = GREEN;
        mat4 modelMatrix = translate(mat4(1), trainPosition);

        modelMatrix = translate(modelMatrix, vec3(-1.25f, 1.45f, 0));
        modelMatrix = scale(modelMatrix, vec3(1.5f, 1.5f, 1.5f));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
    // =================================== 3. BLUE BODY ===================================
    {
        this->activeColor = BLUE;
        mat4 modelMatrix = translate(mat4(1), trainPosition);

        modelMatrix = translate(modelMatrix, vec3(0.75f, 1.1f, 0));
        modelMatrix = scale(modelMatrix, vec3(2.5f, 0.8f, 1.2f));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
    // ================================ 4. PINK CONNECTOR =================================
    {
        this->activeColor = PINK;
        mat4 modelMatrix = translate(mat4(1), trainPosition);

        modelMatrix = translate(modelMatrix, vec3(2.05f, 1.1f, 0));
        modelMatrix = scale(modelMatrix, vec3(0.2f, 0.2f, 0.2f));
        RenderMesh(meshes["box"], shaders["TrainShader"], modelMatrix);
    }
    // ================================== 5. RED WHEELS ===================================
    {
        this->activeColor = RED;
        for (int i = 0; i < 6; i++) {
            CF xPos = -1.6f + (i * 0.65f);

            // Left sidew wheels
            {
                mat4 modelMatrix = translate(mat4(1), trainPosition);

                modelMatrix = translate(modelMatrix, vec3(xPos, 0.35f, 0.6f));
                modelMatrix = scale(modelMatrix, vec3(0.5f, 0.5f, 0.2f));
                RenderMesh(meshes["sphere"], shaders["TrainShader"], modelMatrix);
            }

            // Right side wheels
            {
                mat4 modelMatrix = translate(mat4(1), trainPosition);

                modelMatrix = translate(modelMatrix, vec3(xPos, 0.35f, -0.6f));
                modelMatrix = scale(modelMatrix, vec3(0.5f, 0.5f, 0.2f));
                RenderMesh(meshes["sphere"], shaders["TrainShader"], modelMatrix);
            }
        }
    }

    // Render target camera (dacă este activat)
    if (renderCameraTarget)
    {
        mat4 modelMatrix = translate(mat4(1), camera->GetTargetPosition());
        modelMatrix = scale(modelMatrix, vec3(0.1f));
        RenderMesh(meshes["sphere"], shaders["VertexNormal"], modelMatrix);
    }
}

void Tema2::FrameEnd()
{
    // DrawCoordinateSystem(camera->GetViewMatrix(), projectionMatrix);
}

void Tema2::RenderMesh(Mesh * mesh, Shader * shader, const mat4 & modelMatrix)
{
    if (!mesh || !shader || !shader->program)
        return;

    shader->Use();
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));

    int loc_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3fv(loc_color, 1, glm::value_ptr(this->activeColor));

    mesh->Render();
}

void Tema2::OnInputUpdate(float deltaTime, int mods)
{
    float trainSpeed = 5.0f;
    if (!window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        if (window->KeyHold(GLFW_KEY_W)) trainPosition.x -= trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_S)) trainPosition.x += trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_A)) trainPosition.z += trainSpeed * deltaTime;
        if (window->KeyHold(GLFW_KEY_D)) trainPosition.z -= trainSpeed * deltaTime;
    }

    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        constexpr float cameraSpeed = 2.0f;

        if (window->KeyHold(GLFW_KEY_W)) camera->TranslateForward(cameraSpeed * deltaTime);
        if (window->KeyHold(GLFW_KEY_S)) camera->TranslateForward(-cameraSpeed * deltaTime);
        if (window->KeyHold(GLFW_KEY_A)) camera->TranslateRight(-cameraSpeed * deltaTime);
        if (window->KeyHold(GLFW_KEY_D)) camera->TranslateRight(cameraSpeed * deltaTime);
        if (window->KeyHold(GLFW_KEY_Q)) camera->TranslateUpward(-cameraSpeed * deltaTime);
        if (window->KeyHold(GLFW_KEY_E)) camera->TranslateUpward(cameraSpeed * deltaTime);
    } else {

    }

    // Control FOV / Zoom
    if (isPerspective) {
        if (window->KeyHold(GLFW_KEY_I)) {
            fov += deltaTime * 20.0f;
            projectionMatrix = glm::perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
        }
        if (window->KeyHold(GLFW_KEY_J)) {
            fov -= deltaTime * 20.0f;
            fov = glm::clamp(fov, 10.0f, 120.0f);
            projectionMatrix = glm::perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
        }
    } else {
        if (window->KeyHold(GLFW_KEY_K)) {
            left -= 2.0f * deltaTime; right += 2.0f * deltaTime;
            bottom -= 2.0f * deltaTime; top += 2.0f * deltaTime;
            projectionMatrix = glm::ortho(left, right, bottom, top, zNear, zFar);
        }
        if (window->KeyHold(GLFW_KEY_L)) {
            left += 2.0f * deltaTime; right -= 2.0f * deltaTime;
            bottom += 2.0f * deltaTime; top -= 2.0f * deltaTime;
            projectionMatrix = glm::ortho(left, right, bottom, top, zNear, zFar);
        }
    }
}

void Tema2::OnKeyPress(int key, int mods)
{
    if (key == GLFW_KEY_O) {
        isPerspective = false;
        projectionMatrix = glm::ortho(left, right, bottom, top, zNear, zFar);
    }

    if (key == GLFW_KEY_P) {
        isPerspective = true;
        projectionMatrix = glm::perspective(RADIANS(fov), window->props.aspectRatio, zNear, zFar);
    }

    if (key == GLFW_KEY_T) {
        renderCameraTarget = !renderCameraTarget;
    }
}

void Tema2::OnKeyRelease(int key, int mods) {}

void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        float sensitivityOX = 0.001f;
        float sensitivityOY = 0.001f;

        if (window->GetSpecialKeyState() == 0) {
            renderCameraTarget = false;
            camera->RotateFirstPerson_OY(-deltaX * sensitivityOY);
            camera->RotateFirstPerson_OX(-deltaY * sensitivityOX);
        }
        if (window->GetSpecialKeyState() & GLFW_MOD_CONTROL) {
            renderCameraTarget = true;
            camera->RotateThirdPerson_OY(-deltaX * sensitivityOY);
            camera->RotateThirdPerson_OX(-deltaY * sensitivityOX);
        }
    }
}

void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) {}
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) {}
void Tema2::OnWindowResize(int width, int height) {}