#include "lab_m1/tema2/primitives/mesh_primitives.h"

#include <cmath>
#include <utility>


namespace
{
    const float kPi = 3.14159265358979323846f;
    const float kTwoPi = 2.0f * kPi;


    VertexFormat MakeVertex(const glm::vec3 &position, const glm::vec3 &normal)
    {
        return VertexFormat(position, glm::vec3(1.0f), normal);
    }


    // Adds a triangle whose normal is oriented away from the `inside` point.
    // This keeps the winding / normals correct without hand-computing them.
    void AddTriangle(primitives::MeshData &data, glm::vec3 a, glm::vec3 b, glm::vec3 c, const glm::vec3 &inside)
    {
        glm::vec3 normal = glm::cross(b - a, c - a);
        if (glm::dot(normal, (a + b + c) / 3.0f - inside) < 0.0f)
        {
            std::swap(b, c);
            normal = -normal;
        }
        normal = glm::normalize(normal);

        const unsigned int base = static_cast<unsigned int>(data.vertices.size());

        data.vertices.push_back(MakeVertex(a, normal));
        data.vertices.push_back(MakeVertex(b, normal));
        data.vertices.push_back(MakeVertex(c, normal));

        data.indices.push_back(base + 0);
        data.indices.push_back(base + 1);
        data.indices.push_back(base + 2);
    }


    // Convex quad split into two triangles; the diagonal is a - c.
    void AddQuad(primitives::MeshData &data, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, const glm::vec3 &inside)
    {
        AddTriangle(data, a, b, c, inside);
        AddTriangle(data, a, c, d, inside);
    }


    // Deterministic pseudo random value in [-1, 1).
    float Hash(int i, int j, unsigned int seed)
    {
        float value = std::sin(i * 12.9898f + j * 78.233f + static_cast<float>(seed)) * 43758.5453f;
        value -= std::floor(value);
        return value * 2.0f - 1.0f;
    }


    // Common sphere builder: `maxTheta` limits the polar angle, so that
    // maxTheta = pi gives a full sphere and maxTheta = pi / 2 a semi-sphere.
    primitives::MeshData BuildSphere(int slices, int stacks, float maxTheta, float irregularity, unsigned int seed)
    {
        primitives::MeshData data;

        for (int i = 0; i <= stacks; i++)
        {
            const float theta = maxTheta * static_cast<float>(i) / static_cast<float>(stacks);

            for (int j = 0; j <= slices; j++)
            {
                const float phi = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);

                const glm::vec3 normal(
                    std::sin(theta) * std::cos(phi),
                    std::cos(theta),
                    std::sin(theta) * std::sin(phi));

                const float radius = 1.0f + irregularity * Hash(i, j, seed);

                // TODO(student): recompute the normals from the perturbed
                // positions if a faceted asteroid look (A2) is wanted.
                data.vertices.push_back(MakeVertex(radius * normal, normal));
            }
        }

        for (int i = 0; i < stacks; i++)
        {
            for (int j = 0; j < slices; j++)
            {
                const unsigned int a = static_cast<unsigned int>(i * (slices + 1) + j);
                const unsigned int b = a + static_cast<unsigned int>(slices + 1);
                const unsigned int c = a + 1;
                const unsigned int d = b + 1;

                // Outward facing winding.
                data.indices.push_back(a);
                data.indices.push_back(c);
                data.indices.push_back(b);

                data.indices.push_back(c);
                data.indices.push_back(d);
                data.indices.push_back(b);
            }
        }

        return data;
    }
}   // namespace


primitives::MeshData primitives::Box()
{
    MeshData data;

    const float h = 0.5f;
    const glm::vec3 inside(0.0f);

    glm::vec3 p[8] = {
        glm::vec3(-h, -h, -h), glm::vec3(h, -h, -h), glm::vec3(h, h, -h), glm::vec3(-h, h, -h),
        glm::vec3(-h, -h, h), glm::vec3(h, -h, h), glm::vec3(h, h, h), glm::vec3(-h, h, h),
    };

    AddQuad(data, p[0], p[1], p[2], p[3], inside);   // -Z
    AddQuad(data, p[4], p[5], p[6], p[7], inside);   // +Z
    AddQuad(data, p[0], p[3], p[7], p[4], inside);   // -X
    AddQuad(data, p[1], p[5], p[6], p[2], inside);   // +X
    AddQuad(data, p[0], p[4], p[5], p[1], inside);   // -Y
    AddQuad(data, p[3], p[2], p[6], p[7], inside);   // +Y

    return data;
}


primitives::MeshData primitives::Sphere(int slices, int stacks)
{
    return BuildSphere(slices, stacks, kPi, 0.0f, 0u);
}


primitives::MeshData primitives::SemiSphere(int slices, int stacks)
{
    return BuildSphere(slices, stacks, kPi * 0.5f, 0.0f, 0u);
}


primitives::MeshData primitives::Cone(int slices, float baseRadius, float height)
{
    MeshData data;

    const glm::vec3 apex(0.0f, height, 0.0f);
    const float slope = baseRadius / height;

    // Lateral surface, smooth shaded around the cone axis.
    for (int j = 0; j < slices; j++)
    {
        const float phi0 = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);
        const float phi1 = kTwoPi * static_cast<float>(j + 1) / static_cast<float>(slices);

        const glm::vec3 n0 = glm::normalize(glm::vec3(std::cos(phi0), slope, std::sin(phi0)));
        const glm::vec3 n1 = glm::normalize(glm::vec3(std::cos(phi1), slope, std::sin(phi1)));
        const glm::vec3 nApex = glm::normalize(n0 + n1);

        const glm::vec3 p0(baseRadius * std::cos(phi0), 0.0f, baseRadius * std::sin(phi0));
        const glm::vec3 p1(baseRadius * std::cos(phi1), 0.0f, baseRadius * std::sin(phi1));

        const unsigned int base = static_cast<unsigned int>(data.vertices.size());

        data.vertices.push_back(MakeVertex(p0, n0));
        data.vertices.push_back(MakeVertex(apex, nApex));
        data.vertices.push_back(MakeVertex(p1, n1));

        data.indices.push_back(base + 0);
        data.indices.push_back(base + 1);
        data.indices.push_back(base + 2);
    }

    // Base cap.
    const glm::vec3 inside(0.0f, height * 0.25f, 0.0f);
    for (int j = 0; j < slices; j++)
    {
        const float phi0 = kTwoPi * static_cast<float>(j) / static_cast<float>(slices);
        const float phi1 = kTwoPi * static_cast<float>(j + 1) / static_cast<float>(slices);

        const glm::vec3 p0(baseRadius * std::cos(phi0), 0.0f, baseRadius * std::sin(phi0));
        const glm::vec3 p1(baseRadius * std::cos(phi1), 0.0f, baseRadius * std::sin(phi1));

        AddTriangle(data, glm::vec3(0.0f), p0, p1, inside);
    }

    return data;
}


primitives::MeshData primitives::Wing()
{
    MeshData data;

    const float thickness = 0.06f;

    // The root chord lies on the OY axis (x = 0), the tip is swept backwards.
    const glm::vec3 rootFront(0.0f, 0.0f, 1.0f);
    const glm::vec3 rootBack(0.0f, 0.0f, -1.0f);
    const glm::vec3 tip(1.0f, 0.0f, -0.3f);
    const glm::vec3 inside = (rootFront + rootBack + tip) / 3.0f;

    const glm::vec3 up(0.0f, thickness, 0.0f);

    AddTriangle(data, rootFront + up, rootBack + up, tip + up, inside);          // top
    AddTriangle(data, rootFront - up, rootBack - up, tip - up, inside);          // bottom
    AddQuad(data, rootFront + up, rootBack + up, rootBack - up, rootFront - up, inside);   // root
    AddQuad(data, rootBack + up, tip + up, tip - up, rootBack - up, inside);               // trailing edge
    AddQuad(data, tip + up, rootFront + up, rootFront - up, tip - up, inside);             // leading edge

    return data;
}


primitives::MeshData primitives::Asteroid(int slices, int stacks, float irregularity, unsigned int seed)
{
    return BuildSphere(slices, stacks, kPi, irregularity, seed);
}


primitives::MeshData primitives::Quad()
{
    MeshData data;

    const glm::vec3 normal(0.0f, 0.0f, 1.0f);

    data.vertices.push_back(MakeVertex(glm::vec3(0.0f, 0.0f, 0.0f), normal));
    data.vertices.push_back(MakeVertex(glm::vec3(1.0f, 0.0f, 0.0f), normal));
    data.vertices.push_back(MakeVertex(glm::vec3(1.0f, 1.0f, 0.0f), normal));
    data.vertices.push_back(MakeVertex(glm::vec3(0.0f, 1.0f, 0.0f), normal));

    data.indices = { 0, 1, 2, 0, 2, 3 };

    return data;
}
