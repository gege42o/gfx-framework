#pragma once

#include "lab_m1/tema2/game/space_ship.h"


/*
 * Ship flown by the computer. For the base game it keeps a constant height,
 * flies in a straight line and turns back when it reaches the edge of the map,
 * while keeping its nose along the flight direction.
 *
 * TODO(advanced): patrol around a planet using the same circular motion as a
 * satellite, or chase the player ship.
 */
class AutonomousShip : public SpaceShip
{
 public:
    AutonomousShip();

    void Init(const glm::vec3 &startPosition, const glm::vec3 &startDirection, float speed, float mapHalfSize);

    void Update(float deltaTimeSeconds) override;

    glm::vec3 velocity;
    float mapHalfSize;
};
