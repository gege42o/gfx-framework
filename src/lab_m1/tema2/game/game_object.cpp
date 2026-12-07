#include "lab_m1/tema2/game/game_object.h"

#include <algorithm>


GameObject::GameObject()
{
    position = glm::vec3(0.0f);
    collisionRadius = 1.0f;
    visualScale = 1.0f;
    alpha = 1.0f;
    destroyed = false;
    alive = true;
    destroyDuration = 0.5f;
    destroyTimer = 0.0f;
}


GameObject::~GameObject()
{
}


void GameObject::StartDestroying()
{
    if (destroyed)
    {
        return;
    }

    destroyed = true;
    destroyTimer = 0.0f;
}


float GameObject::GetCollisionRadius() const
{
    return collisionRadius * visualScale;
}


bool GameObject::UpdateDestruction(float deltaTimeSeconds)
{
    destroyTimer += deltaTimeSeconds;

    const float t = (destroyDuration > 0.0f) ? destroyTimer / destroyDuration : 1.0f;

    visualScale = std::max(0.0f, 1.0f - t);
    alpha = visualScale;

    if (t >= 1.0f)
    {
        alive = false;
        return false;
    }

    return true;
}
