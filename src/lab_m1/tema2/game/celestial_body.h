#pragma once

#include <string>

#include "lab_m1/tema2/game/game_object.h"


/*
 * Base class of the static bodies of the solar system. They are spheres of a
 * uniform color that spin around their own vertical axis. They never take part
 * in the destruction animation, they only push the ships / asteroids away.
 */
class CelestialBody : public GameObject
{
 public:
    CelestialBody(const std::string &name, float radius, const glm::vec3 &color);
    virtual ~CelestialBody();

    glm::mat4 GetModelMatrix() const;

 public:
    std::string name;
    float radius;
    glm::vec3 color;

    float spinAngle;
    float spinSpeed;
};


/*
 * The sun stays in the origin of the scene and only rotates around its OY axis.
 */
class Sun : public CelestialBody
{
 public:
    explicit Sun(float radius);

    void Update(float deltaTimeSeconds) override;
};


/*
 * A planet describes a circular orbit (parallel to XOZ) around the sun, with a
 * constant angular speed.
 */
class Planet : public CelestialBody
{
 public:
    Planet(const std::string &name, float radius, const glm::vec3 &color,
           float orbitRadius, float orbitSpeed, float startAngle);

    void Update(float deltaTimeSeconds) override;

 public:
    float orbitRadius;
    float orbitSpeed;
    float orbitAngle;
};


/*
 * A moon orbits its own planet, so its position depends on the parent's
 * current position.
 */
class Satellite : public CelestialBody
{
 public:
    Satellite(const std::string &name, float radius, const glm::vec3 &color, Planet *parent,
              float orbitRadius, float orbitSpeed, float startAngle);

    void Update(float deltaTimeSeconds) override;

 public:
    Planet *parent;
    float orbitRadius;
    float orbitSpeed;
    float orbitAngle;
};
