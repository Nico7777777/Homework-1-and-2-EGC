#ifndef GFXFRAMEWORK_UTILS_H
#define GFXFRAMEWORK_UTILS_H

#endif //GFXFRAMEWORK_UTILS_H

#pragma once
#include "components/simple_scene.h"
using namespace std;
#define CV2 const glm::vec2
#define CV3 const glm::vec3
#define CF const float
#define CB const bool
#define CI const int

#define S_ const std::string&

using namespace glm;
inline vector<ivec2> allDirs = {  {1,0}, // right  -> 0
                {-1, 0}, // left -> 1
                {0,1},  // up    -> 2
                {0,-1}}; // down -> 3

constexpr auto GREEN = vec3(0, 1, 0);
constexpr auto YELLOW = vec3(1, 1, 0);
constexpr auto RED = vec3(1, 0, 0);
constexpr auto GRAY = vec3(0.5, 0.5, 0.5);
constexpr auto DARK_GRAY = vec3(0.3f, 0.3f, 0.3f);
constexpr auto BLACK = vec3(0.0f, 0.0f, 0.0f);
constexpr auto ACCENT = vec3(0.9f, 0.4f, 0.7f); // Alb murdar

constexpr auto BLUE = vec3(0.1, 0, 1);
constexpr auto WHITE = vec3(1, 1, 1);
constexpr auto PINK = vec3(1, 0.8, 0.9);


// Resurse
constexpr auto DARK_GREEN = vec3(0.0f, 0.5f, 0.2f);
constexpr auto GRAIN_COLOR = vec3(0.95f, 0.85f, 0.35f); // galben-auriu (grâne)
constexpr auto STONE_COLOR = vec3(0.6f,  0.6f,  0.6f);  // gri neutru (piatră)
constexpr auto WOOD_COLOR  = vec3(0.55f, 0.35f, 0.15f); // maro (lemn)

constexpr float BTN_W = 200;
constexpr float BTN_H = 80;
// ============================ Culori gari ============================
constexpr auto COLOR_PLATFORM = vec3(0.5f, 0.5f, 0.5f); // Gri
constexpr auto COLOR_BUILDING = vec3(0.9f, 0.9f, 0.9f); // Alb/Crem
constexpr auto COLOR_ROOF = vec3(0.2f, 0.2f, 0.6f);     // Albastru inchis
constexpr auto COLOR_CLOCK = vec3(1.0f, 0.0f, 0.0f);    // Rosu

// ============================ Culori teren ============================
constexpr auto PLAIN_GREEN = vec3(84.0/255, 175.0/255, 89.0/255);
constexpr auto WATER_BLUE = vec3(53.0/255, 152.0/255, 198.0/255);
constexpr auto MOUNTAIN_BROWN = vec3(47.0/155, 78.0/255, 8.0/255);

constexpr auto TEXT_WHITE = vec3(0.8, 1, 1);
// OVER PLAIN
constexpr auto REGULAR_RAIL = vec3(0.1f, 0.1f, 0.1f);
// OVER RIVER -> BRIDGE PART1
constexpr auto WATER_RAIL1 = vec3(0.9f, 0.9f, 0.9f);
// OVER RIVER -> BRIDGE PART2
constexpr auto WATER_RAIL2 = vec3(0.15f, 0.15f, 0.15f);
// OVER MOUNTAIN
constexpr auto MOUNTAIN_RAIL = vec3(0.7f, 0.7f, 0.7f);

inline float i_to_f(CI w) {
    return static_cast<float>(w);
}
inline int f_to_i(CF w) {
    return static_cast<int>(w);
}
inline double f_to_d(CF w) {
    return w;
}
inline float d_to_f(CF w) {
    return w;
}
inline int d_to_i(CI w) {
    return static_cast<int>(w);
}
inline int b_to_i(CB w) {
    return static_cast<int>(w);
}
namespace m1 {
    class Boilerplate final {
    public:
        std::vector<vec2> rect_positions;

        /**
         * @brief Constructor INCOMPATIBIL pentru Singleton
         * @return nothing
         */
        Boilerplate(const Boilerplate&) = delete;

        /**
         * @brief Constructor INCOMPATIBIL pentru Singleton
         * @return nothing
         */
        Boilerplate& operator=(const Boilerplate&) = delete;

        static Boilerplate& GetInstance();

        // --- Funcții de Logică ---
        void DoDashedLine(
            std::unordered_map<std::string, Mesh*>& meshes, CV2 resolution);

        /**
         * @brief Calculeaza si returneaza matricea de model
         * pentru jucatorul 1.
         */
        glm::mat3 GetPlayerModelMatrix(CF y1, bool is_2 = false) const;

        /**
         * @brief Calculeaza si returneaza matricea de model
         * pentru un jucator
         */
        static void CreateRectangleMesh(
            std::unordered_map<std::string, Mesh*>& meshes,
            const std::vector<unsigned int>& indices,
            S_ name, CV3 corner, float width_, float height_, CV3 color
        );

        static Mesh* CreateMushroom(const std::string& name, CV3 leftBottomCorner,
                                    CF scale, CV3 colorCap, CV3 colorStem, bool fill);

        static Mesh* CreateCannon(S_ name, CV3& leftBottomCorner, CF scale,
                                  CV3& baseColor, CV3& cannonColor, bool fill);

        static Mesh* CreateEngineBlock(const std::string& name, CV3 leftBottomCorner,
                                       CF scale, CV3 colorBlock, CV3 colorFlame, const bool fill);


        static void CreateRectangleMeshMirrored(
            unordered_map<string, Mesh*>& meshes,
            const vector<unsigned int>& indices, S_ name,
            CV3 corner, CF width_, CF height_, CV3 color
        );
        // Left paddle (mirror horizontally)
        static mat3 UpdateBallState(vec2 &position, CV2 &direction, CF speed, CF deltaTime);

        static bool verificaColiziune(CF ax, CF ay, CF aLatime, CF aInaltime,
                                      CF bx, CF by, CF bLatime, CF bInaltime);
    private:
        CF player1_X{100.0f}, player2_X{1150.0f};
        static constexpr float width = 25.0f, height = 75.0f, spacing = 21.0f;
        static constexpr int num_rects = 7;
        static constexpr float total_height = num_rects * height + (num_rects - 1) * spacing;
        Boilerplate() = default;
        ~Boilerplate() = default;
    };
}