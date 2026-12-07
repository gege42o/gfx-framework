#include "lab_m1/tema2/game/collision.h"

#include <algorithm>
#include <cmath>


namespace
{
    // Direction from A to B, with a fallback for perfectly overlapped objects.
    glm::vec3 Direction(const glm::vec3 &positionA, const glm::vec3 &positionB)
    {
        const glm::vec3 delta = positionB - positionA;
        const float length = glm::length(delta);

        if (length < 0.0001f)
        {
            return glm::vec3(1.0f, 0.0f, 0.0f);
        }

        return delta / length;
    }
}


bool collision::SpheresOverlap(const glm::vec3 &positionA, float radiusA,
                               const glm::vec3 &positionB, float radiusB)
{
    return glm::distance(positionA, positionB) <= radiusA + radiusB;
}


float collision::PenetrationDepth(const glm::vec3 &positionA, float radiusA,
                                  const glm::vec3 &positionB, float radiusB)
{
    const float sumOfRadii = radiusA + radiusB;
    const float distance = glm::distance(positionA, positionB);

    return std::max(0.0f, sumOfRadii - distance);
}


void collision::Separate(glm::vec3 &positionA, float radiusA,
                         glm::vec3 &positionB, float radiusB)
{
    const float depth = PenetrationDepth(positionA, radiusA, positionB, radiusB);
    if (depth <= 0.0f)
    {
        return;
    }

    const glm::vec3 direction = Direction(positionA, positionB);
    const glm::vec3 offset = direction * (depth * 0.5f);

    positionA -= offset;
    positionB += offset;
}


void collision::SeparateFromStatic(glm::vec3 &position, float radius,
                                   const glm::vec3 &staticPosition, float staticRadius)
{
    const float depth = PenetrationDepth(position, radius, staticPosition, staticRadius);
    if (depth <= 0.0f)
    {
        return;
    }

    // The direction points from the object towards the static body, so the
    // object has to move the opposite way.
    position -= Direction(position, staticPosition) * depth;
}
