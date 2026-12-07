#include "lab_m1/tema2/game/autonomous_ship.h"

#include <cmath>


AutonomousShip::AutonomousShip()
{
    velocity = glm::vec3(0.0f);
    mapHalfSize = 100.0f;
}


void AutonomousShip::Init(const glm::vec3 &startPosition, const glm::vec3 &startDirection, float speed, float mapHalfSize)
{
    position = startPosition;

    const float directionLength = glm::length(startDirection);
    velocity = (directionLength > 0.0001f) ? (startDirection / directionLength) * speed : glm::vec3(0.0f, 0.0f, speed);

    this->mapHalfSize = mapHalfSize;

    // Face the flight direction straight away.
    yaw = std::atan2(velocity.x, velocity.z);
}


void AutonomousShip::Update(float deltaTimeSeconds)
{
    if (destroyed)
    {
        UpdateDestruction(deltaTimeSeconds);
        return;
    }

    position += velocity * deltaTimeSeconds;

    // Bounce back into the map when a border is reached.
    if (position.x > mapHalfSize || position.x < -mapHalfSize)
    {
        velocity.x = -velocity.x;
        position.x = glm::clamp(position.x, -mapHalfSize, mapHalfSize);
    }

    if (position.z > mapHalfSize || position.z < -mapHalfSize)
    {
        velocity.z = -velocity.z;
        position.z = glm::clamp(position.z, -mapHalfSize, mapHalfSize);
    }

    // The ship is always oriented along its velocity (rotation around OY).
    yaw = std::atan2(velocity.x, velocity.z);
}
