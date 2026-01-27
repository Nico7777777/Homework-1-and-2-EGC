#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_texture_coord;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

uniform float Time;
uniform float TreeHeight;
uniform float BendFrequency;
uniform float BendStrength;
uniform int Type;
/*
    The type of object rendered:
    0 - frunzisul copacilor
    1 - trunchiul copacilor
    2 - observator inaltat din lemn
*/
uniform float A_small;   // frunze jos
uniform float A_medium;  // frunze mijloc
uniform float A_large;   // frunze varf

out vec3 world_position;
out vec3 world_normal;

void main()
{
    vec3 pos = v_position;

    // folosim y în world space pentru stabilitate
    float worldY = (Model * vec4(pos, 1.0)).y;
    float t = clamp(worldY / TreeHeight, 0.0, 1.0);

    float wave = sin(Time * BendFrequency + t * 0.5);
    float amplitude = 0.0;

    if (Type == 0) // frunzis
    {
        if (t < 0.33)
            amplitude = A_small;
        else if (t < 0.66)
            amplitude = A_medium;
        else
            amplitude = A_large;

        pos.x += wave * amplitude * t;
    } else if (Type == 1) // trunchi
    {
        float scale = 1.0 - t;
        pos.x *= scale;
        pos.z *= scale;
    }


    vec4 worldPos = Model * vec4(pos, 1.0);

    world_position = worldPos.xyz;
    world_normal = normalize(mat3(Model) * v_normal);

    gl_Position = Projection * View * worldPos;
}
