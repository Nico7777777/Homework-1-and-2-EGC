#include "lab_m1/Tema3/forest_components.h"
#include "lab_m1/Tema3/Tema3.h"
#include "lab_m1/Tema1/Boilerplate.h"

#include <vector>
#include <string>
#include <iostream>

using namespace std;
using namespace m1;


/*
 * To find out more about `FrameStart`, `Update`, `FrameEnd`
 * and the order in which they are called, see `world.cpp`.
 */


Tema3::Tema3() : fireflies{} {
    materialKd = 0.8f;
    materialKs = 0.89f;
    materialShininess = 23;
    type = 0;
    cut_off = 0.0;
}


Tema3::~Tema3() = default;

void Tema3::Init()
{
    const string sourceTextureDir = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "textures", "textures");
    {
        auto* texture = new Texture2D();
        texture->Load2D(PATH_JOIN(sourceTextureDir, "grass_bilboard.png").c_str(), GL_REPEAT);
        mapTextures["grass"] = texture;
    }


    spotLights[0].Position = vec3(2.5, 10, 0.5);
    spotLights[0].Direction = vec3(0, -1, 0);
    spotLights[0].Color = vec3(1, 1, 0.8f); // Alb-galben
    spotLights[0].CutOff = cos(radians(12.5f));
    spotLights[0].OuterCutOff = cos(radians(17.5f));

    spotLights[1].Position = vec3(-3.2, 5, 1.9);
    spotLights[1].Direction = normalize(vec3(-1, -1, -1));
    spotLights[1].Color = vec3(0.9f, 0.2f, 0.7f);
    spotLights[1].CutOff = cos(radians(12.5f));
    spotLights[1].OuterCutOff = cos(radians(17.5f));

    spotLights[2].Position = vec3(-10, 5, -10);
    spotLights[2].Direction = normalize(vec3(1, -1, 1));
    spotLights[2].Color = vec3(0.6f, 1, 0.7f); // Verzui
    spotLights[2].CutOff = cos(radians(12.5f));
    spotLights[2].OuterCutOff = cos(radians(17.5f));

    // Definirea intervalelor cerute
    uniform_real_distribution dist_X(-36.0f, 36.0f), dist_Y(2.0f, 5.0f),
                            dist_Z(-26.0f, 26.0f), dist_variatie(0.5f, 1.5f);
    {
        // Definim punctele geometrice
        auto V0 = vec3(-0.5f, 0, 0.5f);  // Față-Stânga
        auto V1 = vec3(0.5f, 0, 0.5f);   // Față-Dreapta
        auto V2 = vec3(0.5f, 0, -0.5f);  // Spate-Dreapta
        auto V3 = vec3(-0.5f, 0, -0.5f); // Spate-Stânga
        auto Top = vec3(0, 1.0f, 0);      // Vârf

        // Culori
        auto color = vec3(0.4f, 0.2f, 0);

        auto calcNormal = [](CV3 a, CV3 b, CV3 c) {
            return normalize(cross(b - a, c - a));
        };

        vec3 nFront = calcNormal(V0, V1, Top);
        vec3 nRight = calcNormal(V1, V2, Top);
        vec3 nBack  = calcNormal(V2, V3, Top);
        vec3 nLeft  = calcNormal(V3, V0, Top);
        auto nBase  = vec3(0, -1, 0);

        vector vertices = {
            VertexFormat(V0, color, nFront), VertexFormat(V1, color, nFront), VertexFormat(Top, color, nFront),
            VertexFormat(V1, color, nRight), VertexFormat(V2, color, nRight), VertexFormat(Top, color, nRight),
            VertexFormat(V2, color, nBack),  VertexFormat(V3, color, nBack),  VertexFormat(Top, color, nBack),
            VertexFormat(V3, color, nLeft),  VertexFormat(V0, color, nLeft),  VertexFormat(Top, color, nLeft),
            VertexFormat(V0, color, nBase), VertexFormat(V3, color, nBase), VertexFormat(V2, color, nBase),
            VertexFormat(V0, color, nBase), VertexFormat(V2, color, nBase), VertexFormat(V1, color, nBase)
        };

        vector<unsigned int> indices;
        for (int i = 0; i < vertices.size(); i++) indices.push_back(i);

        auto* pyramid = new Mesh("pyramid");
        pyramid->InitFromData(vertices, indices);
        meshes[pyramid->GetMeshID()] = pyramid;
    }
    {
        const auto mesh = new Mesh("cylinder");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "cylinder.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }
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
        const auto mesh = new Mesh("plane");
        mesh->LoadMesh(PATH_JOIN(window->props.selfDir, RESOURCE_PATH::MODELS, "primitives"), "plane50.obj");
        meshes[mesh->GetMeshID()] = mesh;
    }

    // Create a shader program for drawing face polygon with the color of the normal
    {
        const auto shader = new Shader("LabShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1,
            "Tema3", "shaders", "TreesVertex.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1,
            "Tema3", "shaders", "TreesFragment.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }
    {
        const auto shader = new Shader("TerrainShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1,
            "Tema3", "shaders", "TerrainVertex.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1,
            "Tema3", "shaders", "TerrainFragment.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    {
        type = 0;
        cut_off = radians(30.0f);


        constexpr float dist = 2.5f;
        int index = 0;

        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++)
            {
                lightPositions[index] = vec3(i_to_f(i) * dist, 2.0f, i_to_f(j) * dist);
                lightDirections[index] = vec3(0, -1, 0);
                index++;
            }
    }
    int size = Forest::treeTileSize;
    for (int i = -37; i <= 37; i+=size)
        for (int j = -37; j <= 37; j+=size) {
            auto [fst, snd] = Forest::getTreePos({i, j});
            treesPos[(i+37)/size][(j+37)/size] = {fst, snd};
        }

    int index = 0;

    for (int i = -1; i <= 1; i++) {
        for (int j = -1; j <= 1; j++) {
            auto& [center, radius, omega, phase,
                verticalAmp, verticalOmega, verticalPhase] = fireflies[index];

            center = vec3(
                dist_X(Forest::gen),
                dist_Y(Forest::gen),
                dist_Z(Forest::gen)
            );

            radius = 0.5f + dist_variatie(Forest::gen) * 0.3f;
            omega = 0.8f + i_to_f(Forest::int_dis(Forest::gen)) / 100.0f;
            phase = d_to_f(Forest::frac_dis(Forest::gen));

            verticalAmp = 0.2f + dist_variatie(Forest::gen) * 0.1f;
            verticalOmega = 1.5f + dist_variatie(Forest::gen);
            verticalPhase = d_to_f(Forest::frac_dis(Forest::gen)) * 2.0f;

            index++;
        }
    }

}
void Tema3::RenderTree(CV3 position) {
    constexpr float TREE_HEIGHT = 2.5f;

    const auto shader = shaders["LabShader"];
    shader->Use();

    glUniform1f(glGetUniformLocation(shader->program, "A_small"),  0.05f);   // frunze jos
    glUniform1f(glGetUniformLocation(shader->program, "A_medium"), 0.12f);   // frunze mijloc
    glUniform1f(glGetUniformLocation(shader->program, "A_large"),  0.25f);   // frunze varf\

    // ==== UNIFORME COMUNE (o dată pe draw) ====
    glUniform1f(glGetUniformLocation(shader->program, "Time"),
                d_to_f(Engine::GetElapsedTime()));

    glUniform1f(glGetUniformLocation(shader->program, "TreeHeight"),
                TREE_HEIGHT);

    glUniform1f(glGetUniformLocation(shader->program, "BendFrequency"), 1.5f);
    glUniform1f(glGetUniformLocation(shader->program, "BendStrength"), 0.25f);

    // ================= TRUNCHI =================
    glUniform1i(glGetUniformLocation(shader->program, "Type"), 1);
    constexpr auto trunkColor = vec3(0.25f, 0.15f, 0.05f); // Maro
    constexpr auto leafColor = vec3(0.0f, 0.5f, 0.0f);    // Verde

    // 1. Trunchiul (Cilindru)
    // Îl facem înalt astfel încât să iasă puțin prin vârful frunzelor
    auto modelMatrix = mat4(1);
    modelMatrix = translate(modelMatrix, position + vec3(0, 1.25f, 0));
    modelMatrix = scale(modelMatrix, vec3(0.12f, 2.5f, 0.12f));
    RenderSimpleMesh(meshes["cylinder"], shaders["LabShader"], modelMatrix, trunkColor);

    // 2. Frunzișul (Straturi de Box)
    glUniform1i(glGetUniformLocation(shader->program, "Type"), 0);
    constexpr int layers = 7;
    constexpr float baseSize = 1.2f;
    constexpr float heightStep = 0.3f;
    constexpr float sizeStep = 0.15f;

    for (int i = 0; i < layers; i++) {
        CF currentSize = baseSize - i_to_f(i) * sizeStep;
        if (currentSize <= 0) break;

        modelMatrix = mat4(1);
        modelMatrix = translate(modelMatrix, position + vec3(0, 0.8f + i_to_f(i) * heightStep, 0));
        modelMatrix = scale(modelMatrix, vec3(currentSize, 0.25f, currentSize));

        RenderSimpleMesh(meshes["box"], shaders["LabShader"], modelMatrix, leafColor);
    }
}
void Tema3::FrameStart()
{
    glClearColor(0.1f, 0.1f, 0.88f, 0.5f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const ivec2 resolution = window->GetResolution();

    glViewport(0, 0, resolution.x, resolution.y);
}


void Tema3::Update(CF deltaTimeSeconds)
{
    CI size = Forest::treeTileSize;
    for (int i = -37; i <= 37; i+=size)
        for (int j = -37; j <= 37; j+=size) {
            auto [fst, snd] = treesPos[(i+37)/size][(j+37)/size];
            if (!(i == -2 and j == -2))
                RenderTree(vec3(fst, 0, snd));
        }
    // ====================== watch tower =======================
    const auto shader = shaders["LabShader"];
    shader->Use();
    for (int i = 0; i < 3; i++) {
        std::string baseName = "spotLights[" + std::to_string(i) + "]";

        glUniform3f(glGetUniformLocation(shader->program, (baseName + ".Position").c_str()),
                    spotLights[i].Position.x, spotLights[i].Position.y, spotLights[i].Position.z);

        glUniform3f(glGetUniformLocation(shader->program, (baseName + ".Direction").c_str()),
                    spotLights[i].Direction.x, spotLights[i].Direction.y, spotLights[i].Direction.z);

        glUniform1f(glGetUniformLocation(shader->program, (baseName + ".CutOffAngle").c_str()),
                    radians(25.0f));
    }

    glUniform1i(glGetUniformLocation(shader->program, "Type"), 2);
    RenderWatchTower(vec3(0, 0, 0), vec3(0.88f, 0.41, 0.37));

    // ================================ licuricii ========================
    CF time = d_to_f(Engine::GetElapsedTime());
    for (int i = 0; i < 9; i++)
    {
        auto&[center, radius, omega, phase,
            verticalAmp, verticalOmega, verticalPhase] = fireflies[i];

        CF angle = omega * time + phase;

        lightPositions[i].x = center.x + radius * cos(angle);
        lightPositions[i].z = center.z + radius * sin(angle);

        lightPositions[i].y = center.y
                            + verticalAmp * sin(verticalOmega * time + verticalPhase);

        mat4 modelMatrix = translate(mat4(1), lightPositions[i]);
        modelMatrix = scale(modelMatrix, vec3(0.1f));

        RenderSimpleMesh(meshes["sphere"], shaders["LabShader"],
                         modelMatrix, vec3(Forest::frac_dis(Forest::gen)/4,
                             Forest::frac_dis(Forest::gen)/4, Forest::frac_dis(Forest::gen)/4));
    }


    for (auto lightPosition_ : lightPositions)
    {
        auto modelMatrix = translate(mat4(1), lightPosition_);
        modelMatrix = scale(modelMatrix, vec3(0.1f));
        RenderSimpleMesh(meshes["sphere"], shaders["LabShader"], modelMatrix, vec3(1, 1, 0));
    }
    // ================================ terenul ============================
    {
        auto modelMatrix = mat4(1);
        modelMatrix = translate(modelMatrix, vec3(0, -0.01f, 0));
        modelMatrix = scale(modelMatrix, vec3(100.0f, 1.0f, 100.0f));
        constexpr auto terrainColor = vec3(0.1f, 0.2f, 0.05f);

        RenderSimpleMesh(meshes["plane"], shaders["LabShader"], modelMatrix, terrainColor);
    }
}

void Tema3::RenderWatchTower(CV3 position, CV3 color) {
    mat4 modelMatrix;
    const auto woodColor = color;//vec3(0.4f, 0.25f, 0.1f);

    // 1. the 4 longer fences
    vec3 legOffsets[] = { vec3(-0.5f, 0, -0.5f), vec3(0.5f, 0, -0.5f), vec3(-0.5f, 0, 0.5f), vec3(0.5f, 0, 0.5f) };
    for (auto legOffset : legOffsets) {
        modelMatrix = translate(mat4(1), position + legOffset);
        modelMatrix = scale(modelMatrix, vec3(0.15f, 3.5f, 0.15f)); // Picioare subțiri și înalte
        RenderSimpleMesh(meshes["box"], shaders["LabShader"], modelMatrix, woodColor);
    }

    // 2. the floor
    modelMatrix = translate(mat4(1), position + vec3(0, 1.75f, 0));
    modelMatrix = scale(modelMatrix, vec3(1.2f, 0.15f, 1.2f));
    RenderSimpleMesh(meshes["box"], shaders["LabShader"], modelMatrix, woodColor);

    // 3. upper smaller 4 fences
    for (auto legOffset : legOffsets) {
        modelMatrix = translate(mat4(1), position + vec3(0, 1.75f, 0) + legOffset * 0.9f);
        modelMatrix = translate(modelMatrix, vec3(0, 0.5f, 0));
        modelMatrix = scale(modelMatrix, vec3(0.08f, 1.0f, 0.08f));
        RenderSimpleMesh(meshes["box"], shaders["LabShader"], modelMatrix, woodColor);
    }

    // 4. the roof
    modelMatrix = translate(mat4(1), position + vec3(0, 2.75f, 0));
    modelMatrix = scale(modelMatrix, vec3(1.5f, 0.8f, 1.5f));
    RenderSimpleMesh(meshes["pyramid"], shaders["LabShader"], modelMatrix, woodColor * 0.8f);
}
void Tema3::FrameEnd()
{
    // DrawCoordinateSystem();
}


void Tema3::RenderSimpleMesh(const Mesh* mesh, const Shader* shader, const mat4& modelMatrix, CV3& color) const
{
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    for (int i = 0; i < 9; i++)
    {

        string posName = "light_position[" + std::to_string(i) + "]";
        string dirName = "light_direction[" + std::to_string(i) + "]";


        CI light_position_loc = glGetUniformLocation(shader->program, posName.c_str());
        CI light_direction_loc = glGetUniformLocation(shader->program, dirName.c_str());

        glUniform3f(light_position_loc, lightPositions[i].x, lightPositions[i].y, lightPositions[i].z);
        glUniform3f(light_direction_loc, lightDirections[i].x, lightDirections[i].y, lightDirections[i].z);
    }

    CV3 eyePosition = GetSceneCamera()->m_transform->GetWorldPosition();
    CI eye_position = glGetUniformLocation(shader->program, "eye_position");
    glUniform3f(eye_position, eyePosition.x, eyePosition.y, eyePosition.z);

    constexpr float d_max = 30.0f;
    CI d_max_location = glGetUniformLocation(shader->program, "d_max");
    glUniform1f(d_max_location, d_max);

    constexpr auto fog_color = vec3(0.22, 0.22, 0.22);
    CI fog_color_loc = glGetUniformLocation(shader->program, "fog_color");
    glUniform3f(fog_color_loc, fog_color.r, fog_color.g, fog_color.b);

    CI material_shininess = glGetUniformLocation(shader->program, "material_shininess");
    glUniform1i(material_shininess, materialShininess);

    CI material_kd = glGetUniformLocation(shader->program, "material_kd");
    glUniform1f(material_kd, materialKd);

    CI material_ks = glGetUniformLocation(shader->program, "material_ks");
    glUniform1f(material_ks, materialKs);

    CI object_color = glGetUniformLocation(shader->program, "object_color");
    glUniform3f(object_color, color.r, color.g, color.b);


    CI type_loc = glGetUniformLocation(shader->program, "type_of_light");
    glUniform1i(type_loc, type);


    CI cutoff_loc = glGetUniformLocation(shader->program, "cut_off");
    glUniform1f(cutoff_loc, cut_off);


    CI loc_model_matrix = glGetUniformLocation(shader->program, "Model");
    glUniformMatrix4fv(loc_model_matrix, 1, GL_FALSE, value_ptr(modelMatrix));


    mat4 viewMatrix = GetSceneCamera()->GetViewMatrix();
    CI loc_view_matrix = glGetUniformLocation(shader->program, "View");
    glUniformMatrix4fv(loc_view_matrix, 1, GL_FALSE, value_ptr(viewMatrix));

    // Bind projection matrix
    mat4 projectionMatrix = GetSceneCamera()->GetProjectionMatrix();
    CI loc_projection_matrix = glGetUniformLocation(shader->program, "Projection");
    glUniformMatrix4fv(loc_projection_matrix, 1, GL_FALSE, value_ptr(projectionMatrix));

    glUseProgram(shader->program);
    // Draw the object
    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, nullptr);

}


/*
 * Callback functions
 */

void Tema3::OnInputUpdate(CF deltaTime, int mods)
{
    constexpr float speed = 2;

    if (!window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT))
    {
        constexpr auto up = vec3(0, 1, 0);
        CV3 right = GetSceneCamera()->m_transform->GetLocalOXVector();
        vec3 forward = GetSceneCamera()->m_transform->GetLocalOZVector();
        forward = normalize(vec3(forward.x, 0, forward.z));

        if (window->KeyHold(GLFW_KEY_W)) lightPositions[0] -= forward * deltaTime * speed;
        if (window->KeyHold(GLFW_KEY_A)) lightPositions[0] -= right * deltaTime * speed;
        if (window->KeyHold(GLFW_KEY_S)) lightPositions[0] += forward * deltaTime * speed;
        if (window->KeyHold(GLFW_KEY_D)) lightPositions[0] += right * deltaTime * speed;
        if (window->KeyHold(GLFW_KEY_E)) lightPositions[0] += up * deltaTime * speed;
        if (window->KeyHold(GLFW_KEY_Q)) lightPositions[0] -= up * deltaTime * speed;
    }
}


void Tema3::OnKeyPress(CI key, int mods)
{

    if (key == GLFW_KEY_F)
    {
        type = (type + 1) % 2;
    }
    if (key == GLFW_KEY_P)
        materialShininess = materialShininess == 23 ? 90 : 23;
}


void Tema3::OnKeyRelease(int key, int mods)
{
    // Add key release event
}


void Tema3::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    // Add mouse move event
}


void Tema3::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button press event
}


void Tema3::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
    // Add mouse button release event
}


void Tema3::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void Tema3::OnWindowResize(int width, int height)
{
}