#version 330
uniform vec3 object_color;
uniform bool is_outline;
out vec4 out_color;

void main() {
    if (is_outline) {
        out_color = vec4(0, 0, 0, 1); // Muchie neagra
    } else {
        out_color = vec4(object_color, 1);
    }
}