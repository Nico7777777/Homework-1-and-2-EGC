#version 330
layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal; // Important pentru directia muchiei

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;
uniform float outline_width; // 0.0 pentru obiect normal, > 0 pentru contur

void main() {
    vec3 pos = v_position;
    if (outline_width > 0.0) {
        // Deplasăm vertex-ul spre exterior pe direcția normalei
        pos += normalize(v_normal) * outline_width;
    }
    gl_Position = Projection * View * Model * vec4(pos, 1.0);
}