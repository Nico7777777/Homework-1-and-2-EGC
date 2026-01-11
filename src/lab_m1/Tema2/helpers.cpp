// #include "helpers.h"
//
// #include <iostream>
//
// #include "lab_m1/Tema1/transform2D.h"
//
// Mesh* CreateRailCornerMesh(S_ name, vec3 color, CF tileSize, CF thickness)
// {
//     std::vector<VertexFormat> vertices;
//
//     CF h = thickness / 2.0f; // jumătate grosime
//     CF t = tileSize;
//
//     // ───── segment orizontal (dreapta)
//     vertices.emplace_back(vec3(0, t/2 - h, 0), color);
//     vertices.emplace_back(vec3(t/2, t/2 - h, 0), color);
//     vertices.emplace_back(vec3(t/2, t/2 + h, 0), color);
//     vertices.emplace_back(vec3(0, t/2 + h, 0), color);
//
//     // ───── segment vertical (sus)
//     vertices.emplace_back(vec3(t/2 - h, t/2, 0), color);
//     vertices.emplace_back(vec3(t/2 + h, t/2, 0), color);
//     vertices.emplace_back(vec3(t/2 + h, t, 0), color);
//     vertices.emplace_back(vec3(t/2 - h, t, 0), color);
//
//     // Indici pentru două dreptunghiuri
//     const vector<unsigned int> indices = {
//         0, 1, 2, 0, 2, 3, // horizontal
//         4, 5, 6, 4, 6, 7 // vertical
//     };
//
//     const auto mesh = new Mesh(name);
//     mesh->InitFromData(vertices, indices);
//     return mesh;
// }
// void m1::initializeTrainDrawParams(Tema2& t)
// {
//     t.squareSide = 30;
//     t.platformWidth = 94.5;
//     t.platformHeight = 6;
//     t.wheelDiameter = 6;
//     t.bodyBlueHeight = 15;
//     t.bodyBlueWidth = 60;
//     t.pinkDotSide = 3;
//
//     // ======================== RESCALING ========================
//     t.squareSide *= t.scaleX;
//     t.platformWidth *= t.scaleX;
//     t.platformHeight *= t.scaleX;
//     t.wheelDiameter *= t.scaleX;
//     t.bodyBlueHeight *= t.scaleX;
//     t.bodyBlueWidth *= t.scaleX;
//     t.pinkDotSide *= t.scaleX;
//
//     t.corner = vec3(130, 200, 0);
//     t.yellow_platform_offset = vec3(0, t.platformHeight, 0);
//
//     t.bodyBlue_offset = vec3(t.squareSide, 0, 0);
//     t.wheel_offset = vec3(-t.wheelDiameter, t.wheelDiameter + t.platformHeight, 0);
//
//     // ================================ general movement =====================
//     t.trainPosition = vec3(200, 150, 0);
//     Tema2::trainX = f_to_i((t.trainPosition.x + t.tileSize) / i_to_f(Tema2::mapWidth)) + 2;
//     Tema2::trainY = f_to_i((t.trainPosition.y - t.tileSize) / i_to_f(Tema2::mapHeight));
//     Tema2::currentGridPos.x = f_to_i((t.trainPosition.x + t.tileSize) / i_to_f(Tema2::mapWidth)) + 2;
//     Tema2::currentGridPos.y = f_to_i((t.trainPosition.y - t.tileSize) / i_to_f(Tema2::mapHeight));
// }
// using namespace transform2D;
//
// void m1::renderTrainToLeft(Tema2& t) {
//     auto modelMatrix = mat3(1);
//     modelMatrix *= Translate(t.trainPosition.x, t.trainPosition.y);
//     modelMatrix *= Rotate(t.trainRotationAngle - RADIANS(180));
//
//     // std::cout << "spre stanga\n";
//     const auto leftGoMat = modelMatrix * Translate(0, 0.4f * t.tileSize);
//     // t.RenderMesh2D(t.meshes["cabinGreen"], t.shaders["VertexColor"], leftGoMat);// cabina
//     t.RenderMeshEx("cabinGreen", "VertexColor", leftGoMat);
//
//     mat3 platformMatrix = leftGoMat; // platforma
//     platformMatrix *= Translate(0, -t.platformHeight);
//     // RenderMesh2D(meshes["yellow_platform"], shaders["VertexColor"], platformMatrix);
//     t.RenderMeshEx("yellow_platform", "VertexColor", platformMatrix);
//
//     mat3 bodyMatrix = leftGoMat; // corp motor
//     bodyMatrix *= Translate(t.squareSide, 0);
//     // RenderMesh2D(meshes["bodyBlue"], shaders["VertexColor"], bodyMatrix);
//     t.RenderMeshEx("bodyBlue", "VertexColor", bodyMatrix);
//
//     mat3 wheelMatrix = leftGoMat; // roti
//     wheelMatrix *= Translate(t.wheelDiameter, -t.wheelDiameter-t.platformHeight);
//     for (int i = 0; i < 7; i++) {
//         // RenderMesh2D(meshes["wheelRed"], shaders["VertexColor"], wheelMatrix);
//         t.RenderMeshEx("wheelRed", "VertexColor", wheelMatrix);
//         wheelMatrix *= Translate(t.wheelDiameter * 2, 0);
//     }
//     mat3 pinkDotMatrix = leftGoMat;
//     pinkDotMatrix *= Translate(t.squareSide+t.bodyBlueWidth, t.platformHeight);
//     // RenderMesh2D(meshes["pinkDot"], shaders["VertexColor"], pinkDotMatrix);
//     t.RenderMeshEx("pinkDot", "VertexColor", pinkDotMatrix);
// }
// void m1::renderTrainToUp(Tema2& t) {
//     auto modelMatrix = mat3(1);
//     modelMatrix *= Translate(t.trainPosition.x, t.trainPosition.y);
//     modelMatrix *= Rotate(t.trainRotationAngle - RADIANS(180));
//
//     // cout << "spre sus\n";
//     mat3 backMatrix = modelMatrix;
//
//     // ROTAȚIE 90° în sens trigonometric
//     backMatrix *= Rotate(RADIANS(90));
//     backMatrix *= Translate(-t.squareSide + 1.2*t.tileSize, 0);
//
//     // 1. PLATFORMA GALBENĂ (Baza trenului)
//     mat3 platformBackMatrix = backMatrix;
//     platformBackMatrix *= Translate(0, -t.platformHeight);
//     t.RenderMeshEx("yellow_platformBack", "VertexColor", platformBackMatrix);
//
//     // 2. CABINA VERDE (Corpul principal)
//     t.RenderMeshEx("cabinGreenBack", "VertexColor", backMatrix);
//
//     // 3. CORP MOTOR ALBASTRU (Cerc mare central)
//     mat3 bodyBackMatrix = backMatrix;
//     bodyBackMatrix *= Translate(t.squareSide/2, t.squareSide/2);
//     t.RenderMeshEx("bodyBlueBack", "VertexColor", bodyBackMatrix);
//
//     // 4. PUNCT ROZ (Cerc mic în centrul corpului albastru)
//     mat3 pinkBackMatrix = backMatrix;
//     pinkBackMatrix *= Translate(t.squareSide/2, t.squareSide/2);
//     t.RenderMeshEx("pinkDotBack", "VertexColor", pinkBackMatrix);
//
//
//     // 5. DOAR 2 ROȚI ROȘII
//     mat3 wheelBackMatrix = backMatrix;
//     CF wheelSpacing = t.squareSide / 3.0f; // Distanță între cele 2 roți
//     wheelBackMatrix *= Translate(wheelSpacing, -t.wheelDiameter - t.platformHeight);
//
//     // Prima roata
//     t.RenderMeshEx("wheelRedBack", "VertexColor", wheelBackMatrix);
//
//     // A doua roata
//     wheelBackMatrix *= Translate(wheelSpacing, 0);
//     t.RenderMeshEx("wheelRedBack", "VertexColor", wheelBackMatrix);
// }
// void m1::renderTrainToRight(Tema2& t) {
//     // auto modelMatrix = mat3(1);
//     // modelMatrix *= Translate(t.trainPosition.x, t.trainPosition.y);
//     // modelMatrix *= Scale(-1, 1);
//     //
//     // // cout << "spre dreapta\n";
//     // const auto leftGoMat = modelMatrix * Translate(0, 0.4f * t.tileSize);
//     // t.RenderMeshEx("cabinGreen", "VertexColor", leftGoMat);
//     //
//     // const auto platformMatrix = leftGoMat * Translate(0, -t.platformHeight);
//     // t.RenderMeshEx("yellow_platform", "VertexColor", platformMatrix);
//     //
//     // const auto bodyMatrix = leftGoMat * Translate(t.squareSide, 0);
//     // t.RenderMeshEx("bodyBlue", "VertexColor", bodyMatrix);
//     //
//     // auto wheelMatrix = leftGoMat * Translate(t.wheelDiameter, -t.wheelDiameter-t.platformHeight);
//     // for (int i = 0; i < 7; i++) {
//     //     t.RenderMeshEx("wheelRed", "VertexColor", wheelMatrix);
//     //     wheelMatrix *= Translate(t.wheelDiameter * 2, 0);
//     // }
//     // const auto pinkDotMatrix = leftGoMat * Translate(t.squareSide + t.bodyBlueWidth, t.platformHeight);
//     // t.RenderMeshEx("pinkDot", "VertexColor", pinkDotMatrix);
//     // ======================= 1. PLATFORMA  =======================
//     auto modelMatrix = mat4(1);
//     modelMatrix = translate(modelMatrix, vec3(0, 0.1f, 0));
//     modelMatrix = scale(modelMatrix, vec3(4.0f, 0.2f, 2.0f)); // Lungă și lată
//     t.RenderMeshEx("box", "", modelMatrix, YELLOW); //  YELLOW
//
//     // ======================= 2. CABINA =======================
//     modelMatrix = mat4(1);
//     modelMatrix = translate(modelMatrix, vec3(1.2f, 0.8f, 0)); // Poziționată în spate
//     modelMatrix = scale(modelMatrix, vec3(1.5f, 1.5f, 1.8f));
//     t.RenderMeshEx("box", "", modelMatrix, GREEN);//, GREEN);
//
//     // ======================= 3. CORPUL =======================
//     // Deoarece nu ai cilindru, folosim un box lung sau o sferă alungită
//     modelMatrix = mat4(1);
//     modelMatrix = translate(modelMatrix, vec3(-0.5f, 0.6f, 0));
//     modelMatrix = scale(modelMatrix, vec3(2.5f, 1.0f, 1.2f));
//     t.RenderMeshEx("box", "", modelMatrix, BLUE);//, BLUE);
//
//     // ======================= 4. ROTILE =======================
//     constexpr vec3 wheelPositions[] = {
//         vec3(-1.0f, 0.1f, 1.0f), vec3(1.0f, 0.1f, 1.0f),
//         vec3(-1.0f, 0.1f, -1.0f), vec3(1.0f, 0.1f, -1.0f)
//     };
//
//     for (int i = 0; i < 4; i++) {
//         modelMatrix = translate(mat4(1), vec3(0.2f, 0, 0));
//         modelMatrix = translate(modelMatrix, wheelPositions[i]);
//         modelMatrix = scale(modelMatrix, vec3(0.5f, 0.5f, 0.2f)); // O sferă turtită pe axa Z
//         t.RenderMeshEx("sphere", "", modelMatrix, RED);//, RED);
//     }
// }
// void m1::renderTrainToDown(Tema2& t) {
//     auto modelMatrix = mat3(1);
//     modelMatrix *= Translate(t.trainPosition.x + t.tileSize, t.trainPosition.y);
//     modelMatrix *= Rotate(t.trainRotationAngle - RADIANS(180));
//     // modelMatrix *=
//
//     mat3 backMatrix = modelMatrix;
//
//     // ROTAȚIE 90 în sens trigonometric
//     backMatrix *= Rotate(RADIANS(90));
//     backMatrix *= Translate(-d_to_f(t.squareSide) + 1.2*t.tileSize, 0);
//
//     // 1. PLATFORMA GALBENĂ (Baza trenului)
//     mat3 platformBackMatrix = backMatrix;
//     platformBackMatrix *= Translate(0, -t.platformHeight);
//     t.RenderMeshEx("yellow_platformBack", "VertexColor", platformBackMatrix);
//
//     // 2. CABINA VERDE (Corpul principal)
//     t.RenderMeshEx("cabinGreenBack", "VertexColor", backMatrix);
//     mat3 wheelBackMatrix = backMatrix;
//     CF wheelSpacing = t.squareSide / 3.0f; // Distanță între cele 2 roți
//
//     // Prima roata
//     wheelBackMatrix *= Translate(wheelSpacing, -t.wheelDiameter - t.platformHeight);
//     t.RenderMeshEx("wheelRedBack", "VertexColor", wheelBackMatrix);
//
//     // A doua roata
//     wheelBackMatrix *= Translate(wheelSpacing, 0);
//     t.RenderMeshEx("wheelRedBack", "VertexColor", wheelBackMatrix);
// }
//
// void m1::renderRailPlain(Tema2& t, const Rail& rail) {
//     const auto baseMatrix = mat3(1) * Translate(rail.worldPos.x, rail.worldPos.y);
//     t.RenderMeshEx("rail_plain", "VertexColor", baseMatrix);
// }
// void m1::renderRailBridge(Tema2& t, const Rail& rail) {
//     auto baseMatrix = mat3(1);
//     baseMatrix *= Translate(rail.worldPos.x, rail.worldPos.y);
//
//     mat3 up = baseMatrix;
//     up *= Translate(0, 7);
//     t.RenderMeshEx("rail_bridge", "VertexColor", up);
//
//     mat3 down = baseMatrix;
//     down *= Translate(0, -7);
//     t.RenderMeshEx("rail_bridge", "VertexColor", down);
// }
// void m1::renderRailTunnel(Tema2& t, const Rail& rail) {
//     auto baseMatrix = mat3(1);
//     baseMatrix *= Translate(rail.worldPos.x, rail.worldPos.y);
//     if (rail.rotation == RADIANS(90) || rail.rotation == RADIANS(-90)) {
//         baseMatrix *= Rotate(rail.rotation);
//         baseMatrix *= Translate(0, -t.tileSize);
//     }
//
//     t.RenderMeshEx("rail_tunnel_body", "VertexColor", baseMatrix);
//
//     mat3 hole = baseMatrix;
//     hole *= Translate(0, 3);
//     t.RenderMeshEx("rail_tunnel_hole", "VertexColor", hole);
//
//     hole *= Translate(0, 20);
//     t.RenderMeshEx("rail_tunnel_hole", "VertexColor", hole);
// }
//
// void m1::checkForCross(bool &isAutoMoving) {
//     short int neighs = 0;
//     for (const auto &[fst, snd] : dirs) {
//         if (Tema2::railMask[Tema2::trainX + fst][Tema2::trainY + snd])
//             neighs++;
//     }
//     isAutoMoving = neighs <= 2;
// }
//
// void m1::resourceLoad(float& timer, vector<ResourceType>& s, CI idx) {
//     if (timer >= 1.0f) {
//         if (s.size() < 5)
//             switch (idx) {
//             case 0:
//                 s.push_back(WOOD);
//                 break;
//             case 1:
//                 s.push_back(GRAINS);
//                 break;
//             case 2:
//                 s.push_back(ROCK);
//                 break;
//             default:
//                     break;
//             }
//         timer = 0.0f;
//     }
// }
//
// void m1::resourceUnload(float& timer, vector<ResourceType>& s, float& score) {
//     if (timer >= 1.5f) {
//         if (not s.empty()) {
//             const auto element = s[s.size() - 1];
//             s.pop_back();
//             switch (element) {
//                 case WOOD:
//                     score += 2.2f;
//                     break;
//                 case GRAINS:
//                     score += 2.8f;
//                     break;
//                 case ROCK:
//                     score += 3.5f;
//                     break;
//                 default:
//                     break;
//             }
//         }
//         timer = 0.0f;
//     }
// }