#include "lab_m1/tema2/game/asteroid.h"

#include <cstdlib>


Asteroid::Asteroid()
{
    velocity = glm::vec3(0.0f);
    color = glm::vec3(0.5f);
    radius = 1.0f;
    mapHalfSize = 100.0f;
    rotationAxis = glm::vec3(0.0f, 1.0f, 0.0f);
    rotationAngle = 0.0f;
    rotationSpeed = 0.0f;
}


void Asteroid::Init(const glm::vec3 &startPosition, const glm::vec3 &startVelocity, float radius,
                    const glm::vec3 &color, float mapHalfSize)
{
    position = startPosition;
    velocity = startVelocity;
    collisionRadius = radius;
    this->radius = radius;
    this->color = color;
    this->mapHalfSize = mapHalfSize;

    // Random tumble axis, normalized.
    rotationAxis = glm::normalize(glm::vec3(0.3f + rand() % 100 / 100.0f,
                                           0.3f + rand() % 100 / 100.0f,
                                           0.3f + rand() % 100 / 100.0f));
    rotationSpeed = 0.2f + (rand() % 100) / 200.0f;
}


void Asteroid::Update(float deltaTimeSeconds)
{
    if (destroyed)
    {
        UpdateDestruction(deltaTimeSeconds);
        return;
    }

    position += velocity * deltaTimeSeconds;
    rotationAngle += rotationSpeed * deltaTimeSeconds;

    // Direction changes towards the inside of the map at the borders.
    for (int axis = 0; axis < 3; axis++)
    {
        if (position[axis] > mapHalfSize || position[axis] < -mapHalfSize)
        {
            velocity[axis] = -velocity[axis];
            position[axis] = glm::clamp(position[axis], -mapHalfSize, mapHalfSize);
        }
    }
}


glm::mat4 Asteroid::GetModelMatrix() const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, rotationAngle, rotationAxis);
    model = glm::scale(model, glm::vec3(radius * visualScale));

    return model;
}
