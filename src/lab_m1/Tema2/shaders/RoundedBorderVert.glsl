#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;   // existent în VertexFormat, ignorăm dacă nu e folosit
layout(location = 2) in vec2 texCoords; // s-ar putea să nu existe; nu e folosit

uniform mat4 model_matrix;
uniform mat4 view_matrix;
uniform mat4 projection_matrix;

// transmitem coordonata locală (0..1) către fragment shader
// atenție: mesh-ul "terrain_plain" are vertex.position = (x,y,0) cu x,y în [0..1]
out vec2 v_uv;

void main()
{
    v_uv = position.xy; // folosește coordonatele locale din mesh (0..1)
    gl_Position = projection_matrix * view_matrix * model_matrix * vec4(position, 1.0);
}