#include "lab_m1/tema2/hud/health_bar.h"

#include <algorithm>


namespace
{
    const glm::vec3 kBackgroundColor(0.12f, 0.12f, 0.16f);
    const glm::vec3 kEmptyColor(0.85f, 0.20f, 0.20f);
    const glm::vec3 kFullColor(0.25f, 0.90f, 0.35f);

    const float kBorder = 2.0f;
}


HealthBar::HealthBar()
{
    quad = nullptr;
    origin = glm::vec2(0.0f);
    size = glm::vec2(0.0f);
}


void HealthBar::Init(Mesh *quad, const glm::vec2 &origin, const glm::vec2 &size)
{
    this->quad = quad;
    this->origin = origin;
    this->size = size;
}


void HealthBar::Draw(Shader *shader, const glm::ivec2 &resolution, float health, float maxHealth) const
{
    if (quad == nullptr || shader == nullptr || shader->program == 0)
    {
        return;
    }

    const float ratio = (maxHealth > 0.0f) ? glm::clamp(health / maxHealth, 0.0f, 1.0f) : 0.0f;

    shader->Use();

    const glm::mat4 view(1.0f);
    const glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(resolution.x),
                                            0.0f, static_cast<float>(resolution.y),
                                            -1.0f, 1.0f);

    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projection));

    // Background.
    DrawQuad(shader, origin, size, kBackgroundColor);

    // Fill: its width is proportional to the remaining durability.
    const glm::vec2 innerSize(size.x - 2.0f * kBorder, size.y - 2.0f * kBorder);
    const glm::vec2 innerOrigin = origin + glm::vec2(kBorder);

    if (innerSize.x > 0.0f && innerSize.y > 0.0f && ratio > 0.0f)
    {
        const glm::vec3 color = glm::mix(kEmptyColor, kFullColor, ratio);
        DrawQuad(shader, innerOrigin, glm::vec2(innerSize.x * ratio, innerSize.y), color);
    }
}


void HealthBar::DrawQuad(Shader *shader, const glm::vec2 &position, const glm::vec2 &quadSize, const glm::vec3 &color) const
{
    if (quadSize.x <= 0.0f || quadSize.y <= 0.0f)
    {
        return;
    }

    glm::mat4 model(1.0f);
    model = glm::translate(model, glm::vec3(position, 0.0f));
    model = glm::scale(model, glm::vec3(quadSize, 1.0f));

    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(shader->GetUniformLocation("color"), color.r, color.g, color.b);

    quad->Render();
}
