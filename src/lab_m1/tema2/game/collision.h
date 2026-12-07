#pragma once

#include "utils/glm_utils.h"


/*
 * Sphere based collision detection. Every object of the scene is wrapped by a
 * sphere, so two objects touch as soon as the distance between their centers
 * is smaller than the sum of the radii.
 */
namespace collision
{
    bool SpheresOverlap(const glm::vec3 &positionA, float radiusA,
                        const glm::vec3 &positionB, float radiusB);

    // Overlap length on the center-to-center direction (0 if they are apart).
    float PenetrationDepth(const glm::vec3 &positionA, float radiusA,
                           const glm::vec3 &positionB, float radiusB);

    // Moves both objects apart by half of the penetration depth each.
    void Separate(glm::vec3 &positionA, float radiusA,
                  glm::vec3 &positionB, float radiusB);

    // Pushes a movable object out of an immovable one (a celestial body).
    void SeparateFromStatic(glm::vec3 &position, float radius,
                            const glm::vec3 &staticPosition, float staticRadius);
}
