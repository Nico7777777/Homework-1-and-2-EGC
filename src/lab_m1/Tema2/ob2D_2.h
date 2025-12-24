#pragma once

#include <string>

#include "core/gpu/mesh.h"
#define S_ const std::string&

using namespace std;
namespace ob2D
{
    // Create square with given bottom left corner, length and color
    Mesh* CreateSquare   (S_ name, CV3 leftBottomCorner, CV3 color, CF length, bool fill = false);
    Mesh* CreateTrapez   (S_ name, CV3 leftBottomCorner, CV3 color, CF length, bool fill = false);
    Mesh* CreateRectangle(S_ name, CV3 leftBottomCorner, CV3 color, CF width, CF height, bool fill = false);
    Mesh* CreatePathLine (S_ name, CV3 leftBottomCorner, CV3 color, const vector<pair<float, float>> &path);
    Mesh* CreateCircle(S_ name, CV3 center, float length, CV3 color, bool fill = false);


}
