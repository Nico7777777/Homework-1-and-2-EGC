#version 330

in vec3 world_position;
in vec3 world_normal;

uniform vec3 eye_position;
uniform float material_kd;
uniform float material_ks;
uniform int material_shininess;
uniform vec3 object_color;

uniform vec3 light_position[9];
uniform vec3 light_direction[9];
uniform int type_of_light;
uniform float cut_off;

struct SpotLight {
    vec3 Position;
    vec3 Direction;
    vec3 Color;
    float CutOffAngle;
};
uniform SpotLight spotLights[3];

uniform float d_max;      // Distanta de la care totul devine ceata
uniform vec3 fog_color;   // Culoarea cetii

layout(location = 0) out vec4 out_color;

float compute_light(vec3 light_pos, vec3 light_dir, int light_type, float cut_off_angle, vec3 N, vec3 V)
{
    vec3 L = normalize(light_pos - world_position);
    vec3 R = reflect(-L, N);

    float diffuse = material_kd * max(dot(N, L), 0.0);
    float specular = 0.0;
    if (diffuse > 0)
    {
        specular = material_ks * pow(max(dot(V, R), 0.0), material_shininess);
    }

    float light_factor = 0.0;
    if (light_type == 1) // Spotlight
    {
        float spot_light = dot(-L, normalize(light_dir));
        float spot_light_limit = cos(cut_off_angle);
        if (spot_light > spot_light_limit)
        {
            float linear_att = (spot_light - spot_light_limit) / (1.0f - spot_light_limit);
            light_factor = pow(linear_att, 2.0);
        }
    }
    else // Point Light
    {
        float dist = distance(light_pos, world_position);
        light_factor = 1.0 / (1.0 + 0.1 * dist + 0.01 * dist * dist);
    }

    return light_factor * (diffuse + specular);
}
uniform sampler2D texture_1;
uniform int use_texture;

in vec2 TexCoord;

out vec4 FragColor;

void main()
{
    vec3 color;

    if (use_texture == 1)
    color = texture(texture_1, TexCoord).rgb;
    else
    color = object_color;

    FragColor = vec4(color, 1.0);

    vec3 N = normalize(world_normal);
    vec3 V = normalize(eye_position - world_position);

    float ambient_light = 0.25;
    float total_light_contribution = 0.0;

    for(int i = 0; i < 9; i++)
    {
        total_light_contribution += compute_light(light_position[i], light_direction[i], type_of_light, cut_off, N, V);
    }

    for (int i = 0; i < 3; i++)
    {
        float contribution = compute_light(spotLights[i].Position, spotLights[i].Direction, 1, spotLights[i].CutOffAngle, N, V);
        total_light_contribution += contribution;
    }
    // Culoarea obiectului iluminat
    vec3 object_color_lit = object_color * (ambient_light + total_light_contribution);

    // --- CALCUL CEATA ---
    // Distanța d = ||P - C||
    float d = distance(eye_position, world_position);

    // Factorul f_fog = clamp(d / d_max, 0, 1)
    float f_fog = clamp(d / d_max, 0.0, 1.0);
    vec3 final_color = mix(object_color_lit, fog_color, f_fog);

    out_color = vec4(final_color, 1.0);
}