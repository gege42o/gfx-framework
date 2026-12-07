#include "lab_m1/tema2/tema2.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "components/transform.h"

#include "lab_m1/tema2/game/asteroid.h"
#include "lab_m1/tema2/game/autonomous_ship.h"
#include "lab_m1/tema2/game/celestial_body.h"
#include "lab_m1/tema2/game/collision.h"
#include "lab_m1/tema2/game/game_object.h"
#include "lab_m1/tema2/game/projectile.h"
#include "lab_m1/tema2/game/space_ship.h"
#include "lab_m1/tema2/primitives/mesh_primitives.h"

using namespace std;
using namespace m1;


/*
 *  To find out more about `FrameStart`, `Update`, `FrameEnd`
 *  and the order in which they are called, see `world.cpp`.
 */


namespace
{
    // --- world -------------------------------------------------------------
    const float kMapHalfSize = 100.0f;          // the scene is a cube [-100, 100]^3
    const float kSunRadius = 8.0f;
    const int kAsteroidCount = 14;
    const int kAutonomousShipCount = 3;

    // --- player ------------------------------------------------------------
    const float kPlayerMaxHealth = 100.0f;
    const float kPlayerSpeed = 18.0f;           // world units / second
    const float kPlayerYawSpeed = 1.7f;         // radians / second

    // --- weapons -----------------------------------------------------------
    const float kProjectileSpeed = 70.0f;
    const float kProjectileMaxDistance = 130.0f;
    const float kShootCooldown = 0.2f;

    // --- third person camera ----------------------------------------------
    const float kCameraDistance = 9.0f;
    const float kCameraHeight = 3.6f;
    const float kCameraLookAhead = 8.0f;
    const float kCameraSmoothing = 9.0f;        // higher = tighter follow

    // --- durability lost per contact --------------------------------------
    const float kDamageByShip = 5.0f;
    const float kDamageByAsteroid = 10.0f;
    const float kDamageByCelestialBody = 15.0f;
    const float kDamageBySun = 20.0f;


    float RandomFloat(float minValue, float maxValue)
    {
        return minValue + (maxValue - minValue) * static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    }


    template <typename T>
    void DeleteAll(std::vector<T *> &objects)
    {
        for (T *object : objects)
        {
            delete object;
        }
        objects.clear();
    }


    template <typename T>
    void RemoveDeadObjects(std::vector<T *> &objects)
    {
        std::vector<T *> survivors;
        survivors.reserve(objects.size());

        for (T *object : objects)
        {
            if (object->alive)
            {
                survivors.push_back(object);
            }
            else
            {
                delete object;
            }
        }

        objects.swap(survivors);
    }
}   // namespace


Tema2::Tema2()
{
    gameMode = GameMode::PLAY;

    cameraPosition = glm::vec3(0.0f);

    cameraEye = glm::vec3(0.0f);
    cameraTarget = glm::vec3(0.0f);
    cameraInitialized = false;

    sun = nullptr;
    playerShip = nullptr;

    playerMaxHealth = kPlayerMaxHealth;
    playerHealth = kPlayerMaxHealth;

    shootCooldown = 0.0f;
}


Tema2::~Tema2()
{
    delete sun;
    DeleteAll(planets);
    DeleteAll(satellites);
    DeleteAll(asteroids);
    DeleteAll(autonomousShips);
    DeleteAll(projectiles);
    delete playerShip;
}


void Tema2::Init()
{
    // Every mesh is generated in code (see primitives/mesh_primitives.h).
    {
        primitives::MeshData data = primitives::Box();
        CreateMesh("box", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::SemiSphere(28, 10);
        CreateMesh("semisphere", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::Cone(24, 1.0f, 1.0f);
        CreateMesh("cone", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::Wing();
        CreateMesh("wing", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::Sphere(28, 18);
        CreateMesh("sphere", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::Asteroid(18, 12, 0.28f, 7u);
        CreateMesh("asteroid", data.vertices, data.indices);
    }

    {
        primitives::MeshData data = primitives::Quad();
        CreateMesh("quad", data.vertices, data.indices);
    }

    InitShaders();

    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 0.1f, 500.0f);

    // The framework camera is only used in spectator mode.
    GetSceneCamera()->SetPerspective(60.0f, window->props.aspectRatio, 0.1f, 500.0f);

    healthBar.Init(meshes["quad"], glm::vec2(20.0f, 20.0f), glm::vec2(320.0f, 26.0f));

    ResetGame();
}


void Tema2::InitShaders()
{
    // Shader used by every 3D object of the scene.
    {
        Shader *shader = new Shader("TemaShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // Minimal 2D shader used by the HUD.
    {
        Shader *shader = new Shader("HudShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "HudVertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "tema2", "shaders", "HudFragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }
}


Mesh *Tema2::CreateMesh(const char *name, const std::vector<VertexFormat> &vertices, const std::vector<unsigned int> &indices)
{
    unsigned int VAO = 0;
    // Create the VAO and bind it
    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    // Create the VBO and bind it
    unsigned int VBO;
    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    // Send vertices data into the VBO buffer
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices[0]) * vertices.size(), &vertices[0], GL_STATIC_DRAW);

    // Create the IBO and bind it
    unsigned int IBO;
    glGenBuffers(1, &IBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, IBO);

    // Send indices data into the IBO buffer
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices[0]) * indices.size(), &indices[0], GL_STATIC_DRAW);

    // Set vertex position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), 0);

    // Set vertex normal attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(sizeof(glm::vec3)));

    // Set texture coordinate attribute
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(2 * sizeof(glm::vec3)));

    // Set vertex color attribute
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(VertexFormat), (void*)(2 * sizeof(glm::vec3) + sizeof(glm::vec2)));

    // Unbind the VAO
    glBindVertexArray(0);

    // Check for OpenGL errors
    CheckOpenGLError();

    // Mesh information is saved into a Mesh object
    meshes[name] = new Mesh(name);
    meshes[name]->InitFromBuffer(VAO, static_cast<unsigned int>(indices.size()));
    meshes[name]->vertices = vertices;
    meshes[name]->indices = indices;
    return meshes[name];
}


void Tema2::ResetGame()
{
    // Drop the previous world.
    delete sun;
    sun = nullptr;

    DeleteAll(planets);
    DeleteAll(satellites);
    DeleteAll(asteroids);
    DeleteAll(autonomousShips);
    DeleteAll(projectiles);

    delete playerShip;
    playerShip = nullptr;

    // Fresh game state.
    gameMode = GameMode::PLAY;
    playerHealth = playerMaxHealth;
    shootCooldown = 0.0f;
    contactsThisFrame.clear();
    contactsLastFrame.clear();

    // The camera jumps straight behind the new ship, without interpolation.
    cameraInitialized = false;

    InitSolarSystem();
    InitPlayerShip();
    SpawnAsteroids(kAsteroidCount);
    SpawnAutonomousShips(kAutonomousShipCount);

    SnapCameraToShip();
}


void Tema2::InitSolarSystem()
{
    sun = new Sun(kSunRadius);

    struct PlanetSetup
    {
        const char *name;
        float radius;
        glm::vec3 color;
        float orbitRadius;
        float orbitSpeed;
        float startAngle;
        const char *satelliteName;
        float satelliteRadius;
        float satelliteOrbitRadius;
        float satelliteOrbitSpeed;
    };

    const PlanetSetup setups[] = {
        { "Mercur",  1.6f, NormalizedRGB(150, 145, 140), 22.0f, 0.40f, 0.0f, "Mercur I", 0.40f,  3.4f, 2.2f },
        { "Venus",   2.1f, NormalizedRGB(220, 180, 110), 31.0f, 0.30f, 1.4f, "Venus I",  0.50f,  4.0f, 1.8f },
        { "Terra",   2.6f, NormalizedRGB(60, 120, 200),  41.0f, 0.22f, 2.8f, "Luna",     0.60f,  4.8f, 1.5f },
        { "Marte",   1.9f, NormalizedRGB(190, 90, 60),   53.0f, 0.16f, 4.1f, "Phobos",   0.45f,  4.0f, 2.0f },
        { "Jupiter", 4.6f, NormalizedRGB(215, 150, 95),  70.0f, 0.10f, 5.3f, "Europa",   0.70f,  8.0f, 1.2f },
    };

    for (const PlanetSetup &setup : setups)
    {
        Planet *planet = new Planet(setup.name, setup.radius, setup.color,
                                    setup.orbitRadius, setup.orbitSpeed, setup.startAngle);
        planets.push_back(planet);

        Satellite *satellite = new Satellite(setup.satelliteName, setup.satelliteRadius,
                                             glm::vec3(0.75f, 0.75f, 0.78f), planet,
                                             setup.satelliteOrbitRadius, setup.satelliteOrbitSpeed,
                                             setup.startAngle * 2.0f);
        satellites.push_back(satellite);
    }
}


void Tema2::InitPlayerShip()
{
    playerShip = new SpaceShip();

    // Free spot between the orbits of Venus and Terra.
    playerShip->position = glm::vec3(0.0f, 2.0f, 34.0f);
    playerShip->yaw = 0.0f;
}


void Tema2::SpawnAsteroids(int count)
{
    for (int i = 0; i < count; i++)
    {
        // Random position inside the map, but outside the sun.
        glm::vec3 startPosition(RandomFloat(-60.0f, 60.0f),
                                RandomFloat(-25.0f, 25.0f),
                                RandomFloat(-60.0f, 60.0f));

        if (glm::length(startPosition) < 15.0f)
        {
            startPosition += glm::vec3(20.0f, 0.0f, 20.0f);
        }

        glm::vec3 direction(RandomFloat(-1.0f, 1.0f),
                            RandomFloat(-0.2f, 0.2f),
                            RandomFloat(-1.0f, 1.0f));

        if (glm::length(direction) < 0.001f)
        {
            direction = glm::vec3(1.0f, 0.0f, 0.0f);
        }

        const glm::vec3 velocity = glm::normalize(direction) * RandomFloat(4.0f, 10.0f);
        const float radius = RandomFloat(0.8f, 2.4f);
        const glm::vec3 color = NormalizedRGB(static_cast<unsigned char>(90 + rand() % 60),
                                              static_cast<unsigned char>(80 + rand() % 60),
                                              static_cast<unsigned char>(70 + rand() % 60));

        Asteroid *asteroid = new Asteroid();
        asteroid->Init(startPosition, velocity, radius, color, kMapHalfSize);
        asteroids.push_back(asteroid);
    }
}


void Tema2::SpawnAutonomousShips(int count)
{
    for (int i = 0; i < count; i++)
    {
        const glm::vec3 startPosition(RandomFloat(-70.0f, 70.0f),
                                      RandomFloat(-12.0f, 12.0f),
                                      RandomFloat(-70.0f, 70.0f));

        glm::vec3 direction(RandomFloat(-1.0f, 1.0f), 0.0f, RandomFloat(-1.0f, 1.0f));
        if (glm::length(direction) < 0.001f)
        {
            direction = glm::vec3(1.0f, 0.0f, 0.0f);
        }

        AutonomousShip *ship = new AutonomousShip();
        ship->Init(startPosition, direction, RandomFloat(8.0f, 14.0f), kMapHalfSize);
        autonomousShips.push_back(ship);
    }
}


void Tema2::FrameStart()
{
    // Deep space background.
    glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const glm::ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}


void Tema2::Update(float deltaTimeSeconds)
{
    shootCooldown = std::max(0.0f, shootCooldown - deltaTimeSeconds);

    // Player control, followed by the animation of the whole world.
    UpdatePlayerShip(deltaTimeSeconds);
    UpdateCelestialBodies(deltaTimeSeconds);

    // Not all entities need an update (celestial bodies are handled above).
    for (Asteroid *asteroid : asteroids) asteroid->Update(deltaTimeSeconds);
    for (AutonomousShip *ship : autonomousShips) ship->Update(deltaTimeSeconds);
    for (Projectile *projectile : projectiles) projectile->Update(deltaTimeSeconds);

    UpdateCollisions();

    // Objects that finished their destruction animation leave the scene.
    RemoveDeadObjects(asteroids);
    RemoveDeadObjects(autonomousShips);
    RemoveDeadObjects(projectiles);

    UpdateCamera(deltaTimeSeconds);
    RenderScene();
}


void Tema2::UpdatePlayerShip(float deltaTimeSeconds)
{
    if (gameMode != GameMode::PLAY || playerShip == nullptr || playerShip->destroyed)
    {
        return;
    }

    // Yaw around the global OY axis.
    const float yawStep = kPlayerYawSpeed * deltaTimeSeconds;
    if (window->KeyHold(GLFW_KEY_A)) playerShip->RotateYaw(yawStep);
    if (window->KeyHold(GLFW_KEY_D)) playerShip->RotateYaw(-yawStep);

    // Translation: local forward / right axes plus the global OY axis.
    const glm::vec3 forward = playerShip->GetForward();
    const glm::vec3 right = playerShip->GetRight();

    glm::vec3 direction(0.0f);
    if (window->KeyHold(GLFW_KEY_W)) direction += forward;
    if (window->KeyHold(GLFW_KEY_S)) direction -= forward;
    if (window->KeyHold(GLFW_KEY_E)) direction += right;
    if (window->KeyHold(GLFW_KEY_Q)) direction -= right;
    if (window->KeyHold(GLFW_KEY_LEFT_SHIFT)) direction += glm::vec3(0.0f, 1.0f, 0.0f);
    if (window->KeyHold(GLFW_KEY_Z)) direction -= glm::vec3(0.0f, 1.0f, 0.0f);

    // Constant speed, no matter how many keys are pressed at once.
    playerShip->Move(direction, kPlayerSpeed * deltaTimeSeconds);

    // Keep the ship inside the map.
    playerShip->position.x = glm::clamp(playerShip->position.x, -kMapHalfSize, kMapHalfSize);
    playerShip->position.y = glm::clamp(playerShip->position.y, -kMapHalfSize, kMapHalfSize);
    playerShip->position.z = glm::clamp(playerShip->position.z, -kMapHalfSize, kMapHalfSize);

    // TODO(advanced, A4): inertia and braking.
}


void Tema2::UpdateCelestialBodies(float deltaTimeSeconds)
{
    if (sun != nullptr)
    {
        sun->Update(deltaTimeSeconds);
    }

    // Planets first: the moons orbit around the current planet position.
    for (Planet *planet : planets) planet->Update(deltaTimeSeconds);
    for (Satellite *satellite : satellites) satellite->Update(deltaTimeSeconds);
}


void Tema2::UpdateCamera(float deltaTimeSeconds)
{
    if (gameMode == GameMode::PLAY && playerShip != nullptr)
    {
        // Behind and slightly above the ship, looking ahead of the cockpit.
        const glm::vec3 forward = playerShip->GetForward();
        const glm::vec3 desiredEye = playerShip->position - forward * kCameraDistance + glm::vec3(0.0f, kCameraHeight, 0.0f);
        const glm::vec3 desiredTarget = playerShip->position + forward * kCameraLookAhead + glm::vec3(0.0f, 0.8f, 0.0f);

        if (!cameraInitialized)
        {
            cameraEye = desiredEye;
            cameraTarget = desiredTarget;
            cameraInitialized = true;
        }

        // Exponential smoothing keeps the ship on screen while it turns.
        const float blend = 1.0f - std::exp(-kCameraSmoothing * deltaTimeSeconds);
        cameraEye = glm::mix(cameraEye, desiredEye, blend);
        cameraTarget = glm::mix(cameraTarget, desiredTarget, blend);

        cameraPosition = cameraEye;
        viewMatrix = glm::lookAt(cameraEye, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        return;
    }

    // Spectator mode: the framework camera is driven by CameraInput
    // (right mouse button + WASD / QE).
    GetSceneCamera()->Update();
    viewMatrix = GetSceneCamera()->GetViewMatrix();
    cameraPosition = GetSceneCamera()->m_transform->GetWorldPosition();
}


void Tema2::SnapCameraToShip()
{
    if (playerShip == nullptr)
    {
        return;
    }

    const glm::vec3 forward = playerShip->GetForward();

    cameraEye = playerShip->position - forward * kCameraDistance + glm::vec3(0.0f, kCameraHeight, 0.0f);
    cameraTarget = playerShip->position + forward * kCameraLookAhead + glm::vec3(0.0f, 0.8f, 0.0f);
    cameraPosition = cameraEye;
    cameraInitialized = true;
}


void Tema2::UpdateCollisions()
{
    contactsThisFrame.clear();

    CheckProjectileHits();
    CheckPlayerHits();
    CheckAsteroidHits();

    // Continuous contacts are remembered for the next frame.
    contactsLastFrame = contactsThisFrame;

    if (gameMode == GameMode::PLAY && playerHealth <= 0.0f)
    {
        KillPlayer();
    }
}


void Tema2::CheckProjectileHits()
{
    for (Projectile *projectile : projectiles)
    {
        if (!projectile->alive || projectile->destroyed)
        {
            continue;
        }

        const float radius = projectile->GetCollisionRadius();

        // The sun, the planets and the moons simply absorb the projectile.
        bool absorbed = false;

        if (sun != nullptr)
        {
            absorbed = collision::SpheresOverlap(projectile->position, radius, sun->position, sun->GetCollisionRadius());
        }

        for (Planet *planet : planets)
        {
            if (!absorbed)
            {
                absorbed = collision::SpheresOverlap(projectile->position, radius, planet->position, planet->GetCollisionRadius());
            }
        }

        for (Satellite *satellite : satellites)
        {
            if (!absorbed)
            {
                absorbed = collision::SpheresOverlap(projectile->position, radius, satellite->position, satellite->GetCollisionRadius());
            }
        }

        if (absorbed)
        {
            projectile->alive = false;
            continue;
        }

        // Asteroids and autonomous ships are destroyed by a single hit.
        for (Asteroid *asteroid : asteroids)
        {
            if (!asteroid->alive || asteroid->destroyed)
            {
                continue;
            }

            if (collision::SpheresOverlap(projectile->position, radius, asteroid->position, asteroid->GetCollisionRadius()))
            {
                asteroid->StartDestroying();
                projectile->alive = false;
                break;
            }
        }

        if (!projectile->alive)
        {
            continue;
        }

        for (AutonomousShip *ship : autonomousShips)
        {
            if (!ship->alive || ship->destroyed)
            {
                continue;
            }

            if (collision::SpheresOverlap(projectile->position, radius, ship->position, ship->GetCollisionRadius()))
            {
                ship->StartDestroying();
                projectile->alive = false;
                break;
            }
        }
    }
}


void Tema2::CheckPlayerHits()
{
    if (gameMode != GameMode::PLAY || playerShip == nullptr || playerShip->destroyed)
    {
        return;
    }

    const float playerRadius = playerShip->GetCollisionRadius();

    // Celestial bodies do not move: only the ship is pushed out.
    if (sun != nullptr &&
        collision::SpheresOverlap(playerShip->position, playerRadius, sun->position, sun->GetCollisionRadius()))
    {
        collision::SeparateFromStatic(playerShip->position, playerRadius, sun->position, sun->GetCollisionRadius());
        ApplyContactDamage(sun, kDamageBySun);
    }

    for (Planet *planet : planets)
    {
        if (collision::SpheresOverlap(playerShip->position, playerRadius, planet->position, planet->GetCollisionRadius()))
        {
            collision::SeparateFromStatic(playerShip->position, playerRadius, planet->position, planet->GetCollisionRadius());
            ApplyContactDamage(planet, kDamageByCelestialBody);
        }
    }

    for (Satellite *satellite : satellites)
    {
        if (collision::SpheresOverlap(playerShip->position, playerRadius, satellite->position, satellite->GetCollisionRadius()))
        {
            collision::SeparateFromStatic(playerShip->position, playerRadius, satellite->position, satellite->GetCollisionRadius());
            ApplyContactDamage(satellite, kDamageByCelestialBody);
        }
    }

    // Two moving objects are pushed away from each other.
    for (Asteroid *asteroid : asteroids)
    {
        if (!asteroid->alive || asteroid->destroyed)
        {
            continue;
        }

        if (collision::SpheresOverlap(playerShip->position, playerRadius, asteroid->position, asteroid->GetCollisionRadius()))
        {
            collision::Separate(playerShip->position, playerRadius, asteroid->position, asteroid->GetCollisionRadius());
            ApplyContactDamage(asteroid, kDamageByAsteroid);
        }
    }

    for (AutonomousShip *ship : autonomousShips)
    {
        if (!ship->alive || ship->destroyed)
        {
            continue;
        }

        if (collision::SpheresOverlap(playerShip->position, playerRadius, ship->position, ship->GetCollisionRadius()))
        {
            collision::Separate(playerShip->position, playerRadius, ship->position, ship->GetCollisionRadius());
            ApplyContactDamage(ship, kDamageByShip);
        }
    }
}


void Tema2::CheckAsteroidHits()
{
    // Asteroids are pushed out of the celestial bodies.
    for (Asteroid *asteroid : asteroids)
    {
        if (!asteroid->alive || asteroid->destroyed)
        {
            continue;
        }

        const float radius = asteroid->GetCollisionRadius();

        if (sun != nullptr &&
            collision::SpheresOverlap(asteroid->position, radius, sun->position, sun->GetCollisionRadius()))
        {
            collision::SeparateFromStatic(asteroid->position, radius, sun->position, sun->GetCollisionRadius());
        }

        for (Planet *planet : planets)
        {
            if (collision::SpheresOverlap(asteroid->position, radius, planet->position, planet->GetCollisionRadius()))
            {
                collision::SeparateFromStatic(asteroid->position, radius, planet->position, planet->GetCollisionRadius());
            }
        }

        for (Satellite *satellite : satellites)
        {
            if (collision::SpheresOverlap(asteroid->position, radius, satellite->position, satellite->GetCollisionRadius()))
            {
                collision::SeparateFromStatic(asteroid->position, radius, satellite->position, satellite->GetCollisionRadius());
            }
        }

        for (AutonomousShip *ship : autonomousShips)
        {
            if (!ship->alive || ship->destroyed)
            {
                continue;
            }

            if (collision::SpheresOverlap(asteroid->position, radius, ship->position, ship->GetCollisionRadius()))
            {
                collision::Separate(asteroid->position, radius, ship->position, ship->GetCollisionRadius());
            }
        }
    }

    // Asteroid pairs are pushed in opposite directions.
    for (size_t i = 0; i < asteroids.size(); i++)
    {
        Asteroid *first = asteroids[i];

        if (!first->alive || first->destroyed)
        {
            continue;
        }

        for (size_t j = i + 1; j < asteroids.size(); j++)
        {
            Asteroid *second = asteroids[j];

            if (!second->alive || second->destroyed)
            {
                continue;
            }

            if (collision::SpheresOverlap(first->position, first->GetCollisionRadius(),
                                          second->position, second->GetCollisionRadius()))
            {
                collision::Separate(first->position, first->GetCollisionRadius(),
                                    second->position, second->GetCollisionRadius());
            }
        }
    }
}


bool Tema2::ApplyContactDamage(const GameObject *other, float damage)
{
    contactsThisFrame.insert(other);

    // A contact that lasts several frames hurts a single time.
    if (contactsLastFrame.find(other) != contactsLastFrame.end())
    {
        return false;
    }

    playerHealth = std::max(0.0f, playerHealth - damage);
    return true;
}


void Tema2::Shoot()
{
    if (gameMode != GameMode::PLAY || playerShip == nullptr || playerShip->destroyed || shootCooldown > 0.0f)
    {
        return;
    }

    shootCooldown = kShootCooldown;

    const glm::vec3 forward = playerShip->GetForward();

    // Spawn just outside the collision sphere of the ship.
    const glm::vec3 startPosition = playerShip->position + forward * (playerShip->GetCollisionRadius() + 0.6f);

    Projectile *projectile = new Projectile();
    projectile->Init(startPosition, forward, kProjectileSpeed, kProjectileMaxDistance);

    projectiles.push_back(projectile);
}


void Tema2::KillPlayer()
{
    if (playerShip == nullptr)
    {
        return;
    }

    // The spectator camera starts where the ship was destroyed.
    const glm::vec3 eye = playerShip->position + glm::vec3(0.0f, 4.0f, -10.0f);
    glm::vec3 lookDirection = playerShip->position - eye;

    if (glm::length(lookDirection) < 0.001f)
    {
        lookDirection = glm::vec3(0.0f, 0.0f, -1.0f);
    }

    GetSceneCamera()->SetPosition(eye);
    GetSceneCamera()->SetRotation(glm::quatLookAt(glm::normalize(lookDirection), glm::vec3(0.0f, 1.0f, 0.0f)));
    GetSceneCamera()->Update();

    delete playerShip;
    playerShip = nullptr;

    playerHealth = 0.0f;
    gameMode = GameMode::SPECTATOR;

    contactsThisFrame.clear();
    contactsLastFrame.clear();
}


void Tema2::RenderScene()
{
    // The sun is drawn with an emissive color: it is the light source.
    if (sun != nullptr)
    {
        RenderMesh3D(meshes["sphere"], sun->GetModelMatrix(), sun->color, 1.0f, 1.0f);
    }

    for (Planet *planet : planets)
    {
        RenderMesh3D(meshes["sphere"], planet->GetModelMatrix(), planet->color);
    }

    for (Satellite *satellite : satellites)
    {
        RenderMesh3D(meshes["sphere"], satellite->GetModelMatrix(), satellite->color);
    }

    for (Asteroid *asteroid : asteroids)
    {
        RenderMesh3D(meshes["asteroid"], asteroid->GetModelMatrix(), asteroid->color, asteroid->alpha);
    }

    for (AutonomousShip *ship : autonomousShips)
    {
        RenderShip(ship);
    }

    RenderShip(playerShip);

    for (Projectile *projectile : projectiles)
    {
        RenderMesh3D(meshes["sphere"], projectile->GetModelMatrix(), projectile->color, projectile->alpha);
    }
}


void Tema2::RenderShip(const SpaceShip *ship)
{
    if (ship == nullptr || !ship->alive)
    {
        return;
    }

    // All parts keep their transform relative to the ship origin.
    const glm::mat4 shipTransform = ship->GetTransform();

    for (const SpaceShip::Part &part : ship->GetParts())
    {
        RenderMesh3D(meshes[part.meshName], shipTransform * part.localTransform, part.color, ship->alpha);
    }
}


void Tema2::RenderMesh3D(Mesh *mesh, const glm::mat4 &modelMatrix, const glm::vec3 &color, float alpha, float emissive)
{
    Shader *shader = shaders["TemaShader"];

    if (!mesh || !shader || !shader->program)
    {
        return;
    }

    glUseProgram(shader->program);

    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(viewMatrix));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projectionMatrix));

    const glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(modelMatrix)));
    glUniformMatrix3fv(glGetUniformLocation(shader->program, "NormalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));

    glUniform3f(glGetUniformLocation(shader->program, "object_color"), color.r, color.g, color.b);
    glUniform3f(glGetUniformLocation(shader->program, "light_position"), 0.0f, 0.0f, 0.0f);
    glUniform3f(glGetUniformLocation(shader->program, "eye_position"), cameraPosition.x, cameraPosition.y, cameraPosition.z);
    glUniform1f(glGetUniformLocation(shader->program, "alpha"), alpha);
    glUniform1f(glGetUniformLocation(shader->program, "emissive"), emissive);

    mesh->Render();
}


void Tema2::RenderHud()
{
    if (gameMode != GameMode::PLAY)
    {
        return;
    }

    // The HUD is drawn on top of the 3D scene.
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    healthBar.Draw(shaders["HudShader"], window->GetResolution(), playerHealth, playerMaxHealth);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}


void Tema2::FrameEnd()
{
    RenderHud();
}


/*
 *  These are callback functions. To find more about callbacks and
 *  how they behave, see `input_controller.h`.
 */


void Tema2::OnInputUpdate(float deltaTime, int mods)
{
    // The player ship is driven from Update() (see UpdatePlayerShip), so that
    // the control and the collision pass always use the same frame delta.
}


void Tema2::OnKeyPress(int key, int mods)
{
    if (key == GLFW_KEY_SPACE)
    {
        Shoot();
    }

    // Restart, as required, from the spectator mode (after the ship is lost).
    if (key == GLFW_KEY_R && gameMode == GameMode::SPECTATOR)
    {
        ResetGame();
    }
}


void Tema2::OnKeyRelease(int key, int mods)
{
}


void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
}


void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    if (IS_BIT_SET(button, GLFW_MOUSE_BUTTON_LEFT))
    {
        Shoot();
    }
}


void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}


void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void Tema2::OnWindowResize(int width, int height)
{
    if (height == 0)
    {
        return;
    }

    const float aspectRatio = static_cast<float>(width) / static_cast<float>(height);

    projectionMatrix = glm::perspective(RADIANS(60), aspectRatio, 0.1f, 500.0f);
    GetSceneCamera()->SetPerspective(60.0f, aspectRatio, 0.1f, 500.0f);
}
