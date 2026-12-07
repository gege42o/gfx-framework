#pragma once

#include <vector>

#include "core/gpu/vertex_format.h"
#include "utils/glm_utils.h"


/*
 * Programmatic generators for every primitive used by the solar system.
 * The functions only fill vertex/index buffers; uploading them to the GPU is
 * the scene's job (see Tema2::CreateMesh).
 *
 * All primitives are generated around the origin and have unit-ish size, so
 * that the caller can place them through the usual translate/rotate/scale
 * operations. Vertex colors are left white on purpose: the drawing color is
 * sent per object through the `object_color` shader uniform.
 */
namespace primitives
{
    struct MeshData
    {
        std::vector<VertexFormat> vertices;
        std::vector<unsigned int> indices;
    };

    // Unit cube centered in the origin; flat normals (one set per face).
    MeshData Box();

    // Full sphere of radius 1, built from parallels and meridians.
    MeshData Sphere(int slices = 24, int stacks = 16);

    // Upper half of a sphere of radius 1 (used for the cockpit).
    MeshData SemiSphere(int slices = 24, int stacks = 8);

    // Cone sitting on the XOZ plane: base of radius `baseRadius` at y = 0,
    // apex at (0, height, 0).
    MeshData Cone(int slices = 20, float baseRadius = 1.0f, float height = 1.0f);

    // Triangular prism lying in the XOZ plane, thin along OY (ship wing).
    MeshData Wing();

    // Sphere whose radius is randomly perturbed; reuse it for all asteroids
    // and differentiate them through scale and color.
    MeshData Asteroid(int slices = 16, int stacks = 12, float irregularity = 0.25f, unsigned int seed = 1u);

    // Unit quad in the XOY plane, from (0, 0) to (1, 1). Used by the HUD.
    MeshData Quad();
}
