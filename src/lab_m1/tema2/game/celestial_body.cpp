#include "lab_m1/tema2/game/celestial_body.h"

#include <cmath>


// ---------------------------------------------------------------------------
// CelestialBody
// ---------------------------------------------------------------------------

CelestialBody::CelestialBody(const std::string &name, float radius, const glm::vec3 &color)
{
    this->name = name;
    this->radius = radius;
    this->color = color;

    collisionRadius = radius;
    spinAngle = 0.0f;
    spinSpeed = 0.2f;
}


CelestialBody::~CelestialBody()
{
}


glm::mat4 CelestialBody::GetModelMatrix() const
{
    glm::mat4 model(1.0f);
    model = glm::translate(model, position);
    model = glm::rotate(model, spinAngle, glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(radius * visualScale));

    return model;
}


// ---------------------------------------------------------------------------
// Sun
// ---------------------------------------------------------------------------

Sun::Sun(float radius) : CelestialBody("Sun", radius, glm::vec3(1.0f, 0.85f, 0.25f))
{
    position = glm::vec3(0.0f);
    spinSpeed = 0.15f;
}


void Sun::Update(float deltaTimeSeconds)
{
    // The center of the sun never moves; only its rotation changes.
    position = glm::vec3(0.0f);
    spinAngle += spinSpeed * deltaTimeSeconds;
}


// ---------------------------------------------------------------------------
// Planet
// ---------------------------------------------------------------------------

Planet::Planet(const std::string &name, float radius, const glm::vec3 &color,
               float orbitRadius, float orbitSpeed, float startAngle)
    : CelestialBody(name, radius, color)
{
    this->orbitRadius = orbitRadius;
    this->orbitSpeed = orbitSpeed;
    this->orbitAngle = startAngle;

    spinSpeed = 0.6f;

    Update(0.0f);
}


void Planet::Update(float deltaTimeSeconds)
{
    orbitAngle += orbitSpeed * deltaTimeSeconds;
    spinAngle += spinSpeed * deltaTimeSeconds;

    // Circular orbit with a constant radius, in a plane parallel to XOZ.
    position = glm::vec3(orbitRadius * std::cos(orbitAngle), 0.0f, orbitRadius * std::sin(orbitAngle));
}


// ---------------------------------------------------------------------------
// Satellite
// ---------------------------------------------------------------------------

Satellite::Satellite(const std::string &name, float radius, const glm::vec3 &color, Planet *parent,
                     float orbitRadius, float orbitSpeed, float startAngle)
    : CelestialBody(name, radius, color)
{
    this->parent = parent;
    this->orbitRadius = orbitRadius;
    this->orbitSpeed = orbitSpeed;
    this->orbitAngle = startAngle;

    spinSpeed = 1.0f;

    Update(0.0f);
}


void Satellite::Update(float deltaTimeSeconds)
{
    orbitAngle += orbitSpeed * deltaTimeSeconds;
    spinAngle += spinSpeed * deltaTimeSeconds;

    // The orbit is relative to the current position of the parent planet.
    const glm::vec3 center = (parent != nullptr) ? parent->position : glm::vec3(0.0f);

    position = center + glm::vec3(orbitRadius * std::cos(orbitAngle), 0.0f, orbitRadius * std::sin(orbitAngle));
}
