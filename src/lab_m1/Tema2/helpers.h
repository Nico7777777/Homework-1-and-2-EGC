// #ifndef GFXFRAMEWORK_HELPERS_H
// #define GFXFRAMEWORK_HELPERS_H
// #include "lab_m1/Tema1/Boilerplate.h"
//
// #endif
// #include "Tema2.h"
//
// namespace m1 {
//     // 0 -> right; 1 -> left; 2 -> up; 3 -> down
//     const vector<pair<int, int>> dirs = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
//     const vector secondaryIndices = { 29, 57, 88 };
//
//     const vector path = {
//         1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
//         0, 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0,
//         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0,
//         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2,
//         2, 2, 2, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3,
//         3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
//         2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1,
//         1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1,
//         1, 1, 1, 1, 1, 3, 3, 1, 1, 1, 2, 2, 2, 2, 2, 2
//     };
//     inline bool munte1(CI x, CI y) {
//         return 2 < x && x <= 6 && y > 15 && y <= 20;
//     }
//     inline bool munte2(CI x, CI y) {
//         return x > 11 && x <= 17 && 9 < y && y <= 12;
//     }
//     inline bool munte3(CI x, CI y) {
//         return (x > 25 && 10 < y && y <= 13)
//         || (x > 27 && x < 39 && 13 < y && y <= 14);
//     }
//     inline bool river(CI x, CI y, const Tema2 *t) {
//         return (x < 12 && (y == 2 || y == 3))
//             || ((x == 12 || x == 13) && 2 <= y && y < 5)
//             || ((y == 5 || y == 4) && 12 <= x && x < Tema2::getMapWidth());
//     }
//     inline bool stream1(CI x, CI y, const Tema2 *t) {
//         return (x == 20 || x == 21) && 5 <= y && y < Tema2::getMapHeight();
//     }
//     inline bool stream2(CI x, CI y, const Tema2 *t) {
//         return ((x == 29 || x == 30) && 5 <= y && y < 19)
//                 || ((y == 17 || y == 18) && 30 <= x && x < 33)
//                 || ((x == 33 || x == 34) && 17 <= y && y < Tema2::getMapHeight());
//     }
//
//     Mesh* CreateRailCornerMesh(S_ name, vec3 color, CF tileSize, CF thickness);
//     void initializeTrainDrawParams(Tema2& t);
//     void renderTrainToLeft(Tema2& t);
//     void renderTrainToRight(Tema2& t);
//     void renderTrainToDown(Tema2& t);
//     void renderTrainToUp(Tema2& t);
//
//     void renderRailPlain(Tema2& t, const Rail& rail);
//     void renderRailBridge(Tema2& t, const Rail& rail);
//     void renderRailTunnel(Tema2& t, const Rail& rail);
//
//     void checkForCross(bool &isAutoMoving);
//     inline int MOD(CI a, CI b) {
//         if (a > b)
//             return a - b;
//         return b - a;
//     }
//     void resourceLoad(float& timer, vector<ResourceType>& s, CI idx);
//     void resourceUnload(float& timer, vector<ResourceType>& s, float& score);
// }
//
// namespace SecondaryStation {
//     inline vector<VertexFormat> getVertices(CF tileSize) {
//         CF unit = tileSize / 2.0f;
//         const vector vertices = {
//             // 1. Linia orizontala
//             VertexFormat(vec3(0, 0, 0), ACCENT), // stanga jos
//             VertexFormat(vec3(unit * 4, 0, 0), ACCENT), // dreapta jos
//             VertexFormat(vec3(unit * 4, unit * 0.3f, 0), ACCENT), // dreapta sus
//             VertexFormat(vec3(0, unit * 0.3f, 0), ACCENT), // stanga sus
//
//             // 2. Patratul gri
//             VertexFormat(vec3(unit, unit * 0.3f, 0), GRAY), // stanga jos
//             VertexFormat(vec3(unit * 3, unit * 0.3f, 0), GRAY), // dreapta jos
//             VertexFormat(vec3(unit * 3, unit * 2.0f, 0), GRAY), // dreapta sus
//             VertexFormat(vec3(unit, unit * 2.0f, 0), GRAY) // stanga sus
//         };
//         return vertices;
//     }
//     inline vector<unsigned int> getIndices() {
//         return {
//             0, 1, 2, 0, 2, 3, // Platforma
//             4, 5, 6, 4, 6, 7  // Pătratul
//         };
//     }
// }
//
// namespace MainStation {
//     inline vector<VertexFormat> getVertices(CF tileSize) {
//         CF unit = tileSize / 2.0f;
//         const vector vertices = {
//             // 1. Platforma mai lungă
//             VertexFormat(vec3(0, 0, 0), DARK_GRAY),
//             VertexFormat(vec3(unit * 5, 0, 0), DARK_GRAY),
//             VertexFormat(vec3(unit * 5, unit * 0.4f, 0), DARK_GRAY),
//             VertexFormat(vec3(0, unit * 0.4f, 0), DARK_GRAY),
//
//             // 2. Corpul principal (Pătrat mai mare)
//             VertexFormat(vec3(unit * 1.5f, unit * 0.4f, 0),  GRAY),
//             VertexFormat(vec3(unit * 4.0f, unit * 0.4f, 0),  GRAY),
//             VertexFormat(vec3(unit * 4.0f, unit * 2.4f, 0),  GRAY),
//             VertexFormat(vec3(unit * 1.5f, unit * 2.4f, 0),  GRAY),
//
//             // 3. Detaliu suplimentar (Pătrat mic deasupra - turn/etaj)
//             VertexFormat(vec3(unit * 2, unit * 2.4f, 0),  WHITE),
//             VertexFormat(vec3(unit * 3.5f, unit * 2.4f, 0),  WHITE),
//             VertexFormat(vec3(unit * 3.5f, unit * 3.0f, 0),  WHITE),
//             VertexFormat(vec3(unit * 2, unit * 3.0f, 0),  WHITE)
//         };
//         return vertices;
//     }
//     inline vector<unsigned int> getIndices() {
//         return {
//             0, 1, 2, 0, 2, 3,    // Platforma
//             4, 5, 6, 4, 6, 7,    // Corp principal
//             8, 9, 10, 8, 10, 11  // Turn/Detaliu
//         };
//     }
// }
//
