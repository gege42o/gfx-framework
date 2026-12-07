#pragma once

#include "utils/glm_utils.h"


/*
 * Base class of everything that lives in the solar system and takes part in
 * collisions: the player ship, the autonomous ships, the asteroids, the
 * projectiles and the celestial bodies.
 *
 * A "live" object is updated and drawn. When it is hit, StartDestroying() puts
 * it into the shrinking animation: the object stops interacting with the world
 * (the scene skips it in the collision pass) and, once the animation ends,
 * `alive` becomes false and the scene deletes it.
 */
class GameObject
{
 public:
    GameObject();
    virtual ~GameObject();

    virtual void Update(float deltaTimeSeconds) = 0;

    // Starts the "hit" animation. Calling it twice has no extra effect.
    void StartDestroying();

    // Current radius of the collision sphere (the visual scale is applied).
    float GetCollisionRadius() const;

 public:
    glm::vec3 position;

    // Radius of the collision sphere when the object is drawn at scale 1.
    float collisionRadius;

    // Uniform scale applied to the model; reduced by the destruction animation.
    float visualScale;

    float alpha;

    // True while the destruction animation runs: no collisions, no behaviour.
    bool destroyed;

    // False once the object must be removed from the scene.
    bool alive;

 protected:
    // Advances the shrink animation; returns false when it has finished.
    bool UpdateDestruction(float deltaTimeSeconds);

    float destroyDuration;
    float destroyTimer;
};
