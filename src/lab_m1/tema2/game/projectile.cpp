#include "lab_m1/tema2/game/projectile.h"


Projectile::Projectile()
{
    velocity = glm::vec3(0.0f);
    color = glm::vec3(1.0f, 0.95f, 0.35f);
    radius = 0.3f;
    travelledDistance = 0.0f;
    maxDistance = 100.0f;

    collisionRadius = radius;
}


void Projectile::Init(const glm::vec3 &startPosition, const glm::vec3 &direction, float speed, float maxDistance)
{
    position = startPosition;

    const float directionLength = glm::length(direction);
    velocity = (directionLength > 0.0001f) ? (direction / directionLength) * speed : glm::vec3(0.0f, 0.0f, speed);

    travelledDistance = 0.0f;
    this->maxDistance = maxDistance;
}


void Projectile::Update(float deltaTimeSeconds)
{
    if (destroyed)
    {
        UpdateDestruction(deltaTimeSeconds);
        return;
    }

    const glm::vec3 step = velocity * deltaTimeSeconds;

    position += step;
    travelledDistance += glm::length(step);

    // The flight ends at the maximum distance, or at the edge of the map.
    if (travelledDistance >= maxDistance)
    {
        alive = false;
    }
}


glm::mat4 Projectile::GetModelMatrix() const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::scale(model, glm::vec3(radius * visualScale));

    return model;
}
