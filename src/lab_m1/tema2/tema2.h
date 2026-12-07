#pragma once

#include <set>
#include <vector>

#include "components/simple_scene.h"
#include "lab_m1/tema2/hud/health_bar.h"


// Game entities, defined in `game/`.
class Asteroid;
class AutonomousShip;
class CelestialBody;
class GameObject;
class Planet;
class Projectile;
class Satellite;
class SpaceShip;
class Sun;


namespace m1
{
    /*
     * Solar system exploration game.
     *
     * Skeleton scope:
     *   - a sun, five planets with one moon each, asteroids and three
     *     autonomous ships;
     *   - a player ship built from six primitives, flown from the keyboard,
     *     followed by a third person camera;
     *   - projectiles, sphere based collisions, durability and the HUD bar;
     *   - a free spectator camera once the ship is destroyed (R restarts).
     */
    class Tema2 : public gfxc::SimpleScene
    {
     public:
        enum class GameMode
        {
            PLAY,       // the player flies the ship
            SPECTATOR   // the ship was destroyed, free camera
        };

        Tema2();
        ~Tema2();

        void Init() override;

        Mesh *CreateMesh(const char *name, const std::vector<VertexFormat> &vertices, const std::vector<unsigned int> &indices);

     private:
        // --- setup ---------------------------------------------------------
        void InitShaders();
        void ResetGame();

        void InitSolarSystem();
        void InitPlayerShip();
        void SpawnAsteroids(int count);
        void SpawnAutonomousShips(int count);

        // --- update --------------------------------------------------------
        void UpdatePlayerShip(float deltaTimeSeconds);
        void UpdateCelestialBodies(float deltaTimeSeconds);
        void UpdateCamera(float deltaTimeSeconds);
        void SnapCameraToShip();

        void UpdateCollisions();
        void CheckProjectileHits();
        void CheckPlayerHits();
        void CheckAsteroidHits();

        // Returns true when the contact is new (continuous contact hurts once).
        bool ApplyContactDamage(const GameObject *other, float damage);

        void Shoot();
        void KillPlayer();
        void CleanupObjects();

        // --- rendering -----------------------------------------------------
        void RenderScene();
        void RenderShip(const SpaceShip *ship);
        void RenderHud();

        void RenderMesh3D(Mesh *mesh, const glm::mat4 &modelMatrix, const glm::vec3 &color,
                          float alpha = 1.0f, float emissive = 0.0f);

        // --- framework callbacks -------------------------------------------
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

     private:
        GameMode gameMode;

        glm::mat4 projectionMatrix;
        glm::mat4 viewMatrix;
        glm::vec3 cameraPosition;

        // Smoothed third person camera state (eye and look-at point).
        glm::vec3 cameraEye;
        glm::vec3 cameraTarget;
        bool cameraInitialized;

        Sun *sun;
        std::vector<Planet *> planets;
        std::vector<Satellite *> satellites;
        std::vector<Asteroid *> asteroids;
        std::vector<AutonomousShip *> autonomousShips;
        std::vector<Projectile *> projectiles;
        SpaceShip *playerShip;

        // Durability of the player ship.
        float playerHealth;
        float playerMaxHealth;

        // Objects touched during the current frame, respectively the previous
        // one; a contact that persists over several frames only hurts once.
        std::set<const GameObject *> contactsThisFrame;
        std::set<const GameObject *> contactsLastFrame;

        // Small delay between two projectiles, so that holding the key does not
        // empty the whole magazine in a few frames.
        float shootCooldown;

        HealthBar healthBar;
    };
}   // namespace m1
