#include "lab_m1/tema2/game/space_ship.h"

#include <cmath>


namespace
{
    const float kPi = 3.14159265358979323846f;

    // Part colors: one distinct color per primitive type.
    const glm::vec3 kBodyColor(0.55f, 0.60f, 0.70f);
    const glm::vec3 kCockpitColor(0.15f, 0.85f, 0.95f);
    const glm::vec3 kThrusterColor(0.95f, 0.45f, 0.15f);
    const glm::vec3 kWingColor(0.32f, 0.34f, 0.40f);
}


SpaceShip::SpaceShip()
{
    yaw = 0.0f;
    collisionRadius = 1.7f;

    BuildModel();
}


SpaceShip::~SpaceShip()
{
}


void SpaceShip::BuildModel()
{
    parts.clear();

    // 1. Central body: a box stretched along the local OZ axis.
    {
        Part part;
        part.meshName = "box";
        part.localTransform = glm::scale(glm::mat4(1.0f), glm::vec3(0.70f, 0.35f, 1.60f));
        part.color = kBodyColor;
        parts.push_back(part);
    }

    // 2. Cockpit: a semi-sphere sitting on the body.
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.16f, 0.25f));
        model = glm::scale(model, glm::vec3(0.45f, 0.40f, 0.70f));

        Part part;
        part.meshName = "semisphere";
        part.localTransform = model;
        part.color = kCockpitColor;
        parts.push_back(part);
    }

    // 3. + 4. Thrusters: cones with their bases facing the back of the ship.
    for (int side = -1; side <= 1; side += 2)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(side * 0.24f, 0.0f, -1.05f));
        model = glm::rotate(model, kPi * 0.5f, glm::vec3(1.0f, 0.0f, 0.0f));   // +OY -> +OZ
        model = glm::scale(model, glm::vec3(0.26f, 0.45f, 0.26f));

        Part part;
        part.meshName = "cone";
        part.localTransform = model;
        part.color = kThrusterColor;
        parts.push_back(part);
    }

    // 5. + 6. Wings: triangular prisms, mirrored with a 180 degrees yaw.
    for (int side = -1; side <= 1; side += 2)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(side * 0.30f, -0.02f, 0.05f));
        if (side < 0)
        {
            model = glm::rotate(model, kPi, glm::vec3(0.0f, 1.0f, 0.0f));
        }
        model = glm::scale(model, glm::vec3(1.30f, 0.55f, 0.60f));

        Part part;
        part.meshName = "wing";
        part.localTransform = model;
        part.color = kWingColor;
        parts.push_back(part);
    }
}


void SpaceShip::Update(float deltaTimeSeconds)
{
    if (destroyed)
    {
        UpdateDestruction(deltaTimeSeconds);
    }
}


glm::mat4 SpaceShip::GetTransform() const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, yaw, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(visualScale));

    return model;
}


const std::vector<SpaceShip::Part> &SpaceShip::GetParts() const
{
    return parts;
}


glm::vec3 SpaceShip::GetForward() const
{
    return glm::vec3(std::sin(yaw), 0.0f, std::cos(yaw));
}


glm::vec3 SpaceShip::GetRight() const
{
    return glm::vec3(-std::cos(yaw), 0.0f, std::sin(yaw));
}


void SpaceShip::Move(const glm::vec3 &direction, float distance)
{
    const float length = glm::length(direction);
    if (length < 0.0001f)
    {
        return;
    }

    position += (direction / length) * distance;
}


void SpaceShip::RotateYaw(float radians)
{
    yaw += radians;
}
