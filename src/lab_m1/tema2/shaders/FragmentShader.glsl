#version 330

// Values received from the vertex shader
in vec3 frag_position;
in vec3 frag_normal;
in vec3 frag_color;

// Uniform properties
uniform vec3 object_color;      // per object tint (vertex colors are white)
uniform vec3 light_position;    // the sun sits in the origin
uniform vec3 eye_position;      // camera position, used by the specular term
uniform float alpha;
uniform float emissive;         // 1.0 for the sun, it ignores the lighting

// Output
layout(location = 0) out vec4 out_color;


void main()
{
    vec3 normal = normalize(frag_normal);
    vec3 light_direction = normalize(light_position - frag_position);
    vec3 view_direction = normalize(eye_position - frag_position);
    vec3 half_vector = normalize(light_direction + view_direction);

    // Simple Blinn-Phong model: enough for uniformly colored primitives.
    float ambient = 0.22;
    float diffuse = max(dot(normal, light_direction), 0.0);
    float specular = 0.25 * pow(max(dot(normal, half_vector), 0.0), 32.0);

    vec3 base_color = frag_color * object_color;
    vec3 lit_color = base_color * (ambient + diffuse) + vec3(specular);

    // Emissive objects (the sun) are drawn with their own color only.
    vec3 color = mix(lit_color, base_color, emissive);

    out_color = vec4(color, alpha);
}
