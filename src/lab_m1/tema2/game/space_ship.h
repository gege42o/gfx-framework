#pragma once

#include <string>
#include <vector>

#include "lab_m1/tema2/game/game_object.h"


/*
 * The ship model, built programmatically from six primitives:
 *
 *   1. body     - box
 *   2. cockpit  - semi-sphere placed on top of the body
 *   3. thruster - cone, left
 *   4. thruster - cone, right
 *   5. wing     - triangular prism, left
 *   6. wing     - triangular prism, right
 *
 * Every part stores a transform relative to the ship origin, so moving or
 * rotating the ship only changes GetTransform(); the parts never move relative
 * to each other. The nose points towards the local +OZ axis.
 */
class SpaceShip : public GameObject
{
 public:
    struct Part
    {
        std::string meshName;
        glm::mat4 localTransform;
        glm::vec3 color;
    };

    SpaceShip();
    ~SpaceShip() override;

    void Update(float deltaTimeSeconds) override;

    // World transform of the whole ship (position * yaw * scale).
    glm::mat4 GetTransform() const;

    const std::vector<Part> &GetParts() const;

    // Direction the ship is facing, in world space.
    glm::vec3 GetForward() const;
    glm::vec3 GetRight() const;

    // Translation along a world space direction (normalized internally, so the
    // speed does not depend on the direction) and yaw around the global OY.
    void Move(const glm::vec3 &direction, float distance);
    void RotateYaw(float radians);

 public:
    float yaw;

 protected:
    void BuildModel();

    std::vector<Part> parts;
};
