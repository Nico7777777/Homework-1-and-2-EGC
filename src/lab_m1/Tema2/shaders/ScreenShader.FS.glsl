#version 330

uniform vec3 Color;

layout(location = 0) out vec4 out_color;

in vec2 texcoord;

void main()
{
    out_color = vec4(Color, 1.0);
}