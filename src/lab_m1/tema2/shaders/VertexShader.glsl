#version 330

// Vertex attributes, matching the VertexFormat layout used by CreateMesh
layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_texcoord;
layout(location = 3) in vec3 v_color;

// Uniform properties
uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

// Inverse transpose of the model matrix, needed for correct normals when the
// model is scaled non-uniformly (the ship parts are).
uniform mat3 NormalMatrix;

// Values sent to the fragment shader
out vec3 frag_position;
out vec3 frag_normal;
out vec3 frag_color;


void main()
{
    vec4 world_position = Model * vec4(v_position, 1.0);

    frag_position = world_position.xyz;
    frag_normal = NormalMatrix * v_normal;
    frag_color = v_color;

    gl_Position = Projection * View * world_position;
}
