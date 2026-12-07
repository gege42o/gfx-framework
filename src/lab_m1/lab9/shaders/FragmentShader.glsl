#version 330

// Input
in vec2 texcoord;

// Uniform properties
uniform sampler2D texture_1;
uniform sampler2D texture_2;
uniform int use_texture2;
uniform float time;
uniform int is_earth;

// Output
layout(location = 0) out vec4 out_color;


void main()
{
    vec4 color = texture(texture_1, texcoord);
    if (color.a < 0.5f)
    {
        discard;
    }

    if (use_texture2 == 1)
    {
        float mixFactor = 0.5f + 0.5f * sin(time) * float(is_earth);
        color = mix(color, texture(texture_2, texcoord), mixFactor);
    }

    out_color = color;

}
