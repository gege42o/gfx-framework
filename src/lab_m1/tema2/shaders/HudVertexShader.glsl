#version 330

// Minimal 2D shader used by the HUD (health bar). The projection is an
// orthographic one expressed in screen pixels, so the model matrix only has to
// position and scale a unit quad.

layout(location = 0) in vec3 v_position;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;


void main()
{
    gl_Position = Projection * View * Model * vec4(v_position, 1.0);
}
