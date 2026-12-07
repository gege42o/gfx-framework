#pragma once

#include "lab_m1/tema2/game/game_object.h"


/*
 * Projectile fired by the player ship. It flies in a straight line along the
 * direction the ship had at launch time and disappears after the first impact
 * or after it covers the maximum distance.
 */
class Projectile : public GameObject
{
 public:
    Projectile();

    void Init(const glm::vec3 &startPosition, const glm::vec3 &direction, float speed, float maxDistance);

    void Update(float deltaTimeSeconds) override;

    glm::mat4 GetModelMatrix() const;

 public:
    glm::vec3 velocity;
    glm::vec3 color;

    float radius;
    float travelledDistance;
    float maxDistance;
};
