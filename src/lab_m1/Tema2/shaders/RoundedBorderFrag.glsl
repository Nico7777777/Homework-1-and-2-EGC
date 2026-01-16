#version 330 core

in vec2 v_uv;

uniform vec3 u_borderColor;
uniform float u_radius;
uniform float u_thickness;

out vec4 FragColor;

float sdRoundedRect(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b;
    vec2 qmax = max(q, vec2(0.0));
    float outsideDist = length(qmax);
    float insideDist = min(max(q.x, q.y), 0.0);
    return outsideDist + insideDist - r;
}

void main()
{
    // center UV in [-0.5,0.5]
    vec2 p = v_uv - vec2(0.5);
    vec2 b = vec2(0.5 - u_radius);
    float sd = sdRoundedRect(p, b, u_radius);

    float halfTh = u_thickness * 0.5;
    float borderMask = smoothstep(halfTh, halfTh * 0.7, abs(sd));
    borderMask = 1.0 - borderMask;
    borderMask = clamp(borderMask, 0.0, 1.0);
    if (borderMask <= 0.001)
    discard;

    FragColor = vec4(u_borderColor, borderMask);
}