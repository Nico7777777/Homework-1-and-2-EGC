#version 330 core

in vec2 v_uv;

uniform vec3 u_borderColor;
uniform float u_radius;    // valori în intervalul [0, 0.5], exprimat în UV (0..1)
uniform float u_thickness; // grosimea în UV (ex: 0.02)

out vec4 FragColor;

// Signed distance to rounded rectangle (centered coordinates)
float sdRoundedRect(vec2 p, vec2 b, float r) {
    // p: point relative la centru (range -0.5..+0.5)
    // b: half-extents minus radius (ex: vec2(0.5 - r))
    vec2 q = abs(p) - b;
    vec2 qmax = max(q, vec2(0.0));
    float outsideDist = length(qmax);
    float insideDist = min(max(q.x, q.y), 0.0);
    return outsideDist + insideDist - r;
}

void main()
{
    // transformăm uv în coordonate centrate în [-0.5,0.5]
    vec2 p = v_uv - vec2(0.5);

    // half box size (în coordonate UV) este 0.5
    vec2 b = vec2(0.5 - u_radius);

    float sd = sdRoundedRect(p, b, u_radius);

    // sd < 0 => interior, sd ~ 0 => on the rounded edge, sd > 0 => outside
    // Vrem o margine subțire: alpha mare când |sd| < thickness/2
    float halfTh = u_thickness * 0.5;

    // border mask: value în [0..1] concentrat în jurul liniei star (sd==0)
    float borderMask = smoothstep(halfTh, halfTh * 0.7, abs(sd));

    // invert borderMask pentru a avea 1 la muchie și 0 în afara
    borderMask = 1.0 - borderMask;

    // De-rezolvăm (suavizare suplimentară)
    borderMask = clamp(borderMask, 0.0, 1.0);

    // Dacă margin e foarte subțire, filtrăm
    if (borderMask <= 0.001)
    discard;

    FragColor = vec4(u_borderColor, borderMask);
}