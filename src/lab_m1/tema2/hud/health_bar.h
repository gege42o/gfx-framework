#pragma once

#include "core/gpu/mesh.h"
#include "core/gpu/shader.h"
#include "utils/glm_utils.h"


/*
 * Screen space durability indicator, drawn as two overlapping rectangles:
 * a fixed background and a fill that shrinks from the right as the ship loses
 * hit points.
 *
 * It is drawn with its own 2D shader (HudVertexShader.glsl /
 * HudFragmentShader.glsl) and an orthographic projection expressed in pixels.
 */
class HealthBar
{
 public:
    HealthBar();

    // `quad` is a unit quad (0,0) - (1,1), `origin` is the bottom-left corner
    // in screen pixels and `size` the total size of the background.
    void Init(Mesh *quad, const glm::vec2 &origin, const glm::vec2 &size);

    void Draw(Shader *shader, const glm::ivec2 &resolution, float health, float maxHealth) const;

 private:
    void DrawQuad(Shader *shader, const glm::vec2 &position, const glm::vec2 &quadSize, const glm::vec3 &color) const;

 private:
    Mesh *quad;
    glm::vec2 origin;
    glm::vec2 size;
};
