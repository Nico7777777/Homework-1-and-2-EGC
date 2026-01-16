#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 texCoords;

uniform mat4 model_matrix;
uniform mat4 view_matrix;
uniform mat4 projection_matrix;
out vec2 v_uv;

void main()
{
    v_uv = position.xy;
    gl_Position = projection_matrix * view_matrix * model_matrix * vec4(position, 1.0);
}