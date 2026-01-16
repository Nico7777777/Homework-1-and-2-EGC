#version 330
layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;
uniform float outline_width;

void main() {
    vec3 pos = v_position;
    if (outline_width > 0.0) {
        pos += normalize(v_normal) * outline_width;
    }
    gl_Position = Projection * View * Model * vec4(pos, 1.0);
}