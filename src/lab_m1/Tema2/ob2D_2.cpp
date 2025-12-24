#include "utils/gl_utils.h"
#include "core/engine.h"
#include "Boilerplate2.h"
#include "ob2D.h"

#include <vector>

Mesh* ob2D::CreateSquare(
    const std::string &name,
    CV3 leftBottomCorner,
    CV3 color,
    CF length,
    const bool fill)
{
    CV3 corner = leftBottomCorner;

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(length, 0, 0), color),
        VertexFormat(corner + glm::vec3(length, length, 0), color),
        VertexFormat(corner + glm::vec3(0, length, 0), color)
    };

    const auto square = new Mesh(name);
    std::vector<unsigned int> indices = { 0, 1, 2, 3 };

    if (!fill) {
        square->SetDrawMode(GL_LINE_LOOP);
    } else {
        // Draw 2 triangles. Add the remaining 2 indices
        indices.push_back(0);
        indices.push_back(2);
    }

    square->InitFromData(vertices, indices);
    return square;
}

Mesh* ob2D::CreateRectangle(
    const std::string &name,
    CV3 leftBottomCorner,
    CV3 color,
    CF width,
    CF height,
    const bool fill)
{
    CV3 corner = leftBottomCorner;

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(width, 0, 0), color),
        VertexFormat(corner + glm::vec3(width, height, 0), color),
        VertexFormat(corner + glm::vec3(0, height, 0), color)
    };

    const auto square = new Mesh(name);
    std::vector<unsigned int> indices = { 0, 1, 2, 3 };

    if (!fill) {
        square->SetDrawMode(GL_LINE_LOOP);
    } else {
        // Draw 2 triangles. Add the remaining 2 indices
        indices.push_back(0);
        indices.push_back(2);
    }

    square->InitFromData(vertices, indices);
    return square;
}

Mesh* ob2D::CreateTrapez(
    const std::string& name,
    CV3 leftBottomCorner,
    CV3 color,
    CF length,
    const bool fill)
{
    CV3 corner = leftBottomCorner;

    const std::vector<VertexFormat> vertices =
    {
        VertexFormat(corner, color),
        VertexFormat(corner + glm::vec3(2 * length, 0, 0), color),
        VertexFormat(corner + glm::vec3(2.5f * length, length, 0), color),
        VertexFormat(corner + glm::vec3(-length * 0.5f, length, 0), color)
    };

    const auto square = new Mesh(name);
    std::vector<unsigned int> indices = { 0, 1, 2, 3 };

    if (!fill) {
        square->SetDrawMode(GL_LINE_LOOP);
    }
    else {
        // Draw 2 triangles. Add the remaining 2 indices
        indices.push_back(0);
        indices.push_back(2);
    }

    square->InitFromData(vertices, indices);
    return square;
}


Mesh* ob2D::CreateCircle(
    const std::string& name,
    const glm::vec3 center,
    const float length,
    glm::vec3 color,
    bool fill)
{
    CV3 corner = center;
    
	constexpr int points = 30;
	constexpr float step = 2 * M_PI / points;

    std::vector<VertexFormat> vertices ={VertexFormat(corner, color)};

	for (int i = 0; i < points; i++) {
		vertices.emplace_back(corner + glm::vec3(
		    length * cos(i_to_f(i) * step),
		    length * sin(i_to_f(i) * step), 0),
		color);
	}



    const auto square = new Mesh(name);
	std::vector<unsigned int> indices;
    for (int i = 1; i < points; i++) {
		indices.push_back(0);
		indices.push_back(i);
		indices.push_back(i + 1);
    }
	indices.push_back(0);
	indices.push_back(points);
	indices.push_back(1);

    if (!fill) {
        square->SetDrawMode(GL_LINE_LOOP);
    }

    square->InitFromData(vertices, indices);
    return square;
}

Mesh* ob2D::CreatePathLine(
    const std::string& name,
    CV3 leftBottomCorner,
    CV3 color,
    const std::vector<std::pair<float, float>> &path
    )
{
    CV3 corner = leftBottomCorner;
    // float length = 5;


    std::vector<VertexFormat> vertices;

    for (const auto & i : path) {
        auto temp = glm::vec3(i.first, i.second, 0);
        vertices.emplace_back(corner + temp, color);
    }


    const auto square = new Mesh(name);
    std::vector<unsigned int> indices;
    square->SetDrawMode(GL_LINES);
    glLineWidth(4.0f);

     for (int i = 0; i < path.size() - 1; i++) {

         indices.push_back(i);
         indices.push_back(i + 1);

     }


    square->InitFromData(vertices, indices);
    return square;
}