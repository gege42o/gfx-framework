#pragma once

#include "lab_m1/tema2/game/game_object.h"


/*
 * Asteroid: an irregular sphere that drifts in a straight line and bounces
 * back when it reaches the edge of the map. All asteroids share the same mesh;
 * they differ through radius, color and velocity.
 */
class Asteroid : public GameObject
{
 public:
    Asteroid();

    void Init(const glm::vec3 &startPosition, const glm::vec3 &startVelocity, float radius,
              const glm::vec3 &color, float mapHalfSize);

    void Update(float deltaTimeSeconds) override;

    glm::mat4 GetModelMatrix() const;

 public:
    glm::vec3 velocity;
    glm::vec3 color;

    float radius;
    float mapHalfSize;

    // Slow tumble, purely visual.
    glm::vec3 rotationAxis;
    float rotationAngle;
    float rotationSpeed;
};
