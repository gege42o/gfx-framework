#version 330

// Input
in vec2 texcoord;

// Uniform properties
uniform sampler2D texture_1;
uniform sampler2D texture_2;
uniform int use_texture2;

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
        color = mix(color, texture(texture_2, texcoord), 0.5f);
    }

    out_color = color;

}
