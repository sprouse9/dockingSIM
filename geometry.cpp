

#include "geometry.h"
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <cmath>


Mesh createCylinderLineMesh()
{
    constexpr int segments = 48;     // circle smoothness
    constexpr int rings = 4;         // rings along cylinder length
    constexpr float frontRadius = 0.15f;
    constexpr float backRadius  = 0.60f;
    constexpr float length = 1.5f;
    constexpr float PI = 3.14159265359f;

    std::vector<float> vertices;

    auto addVertex = [&](float x, float y, float z)
    {
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(z);
    };

    auto addLine = [&](glm::vec3 a, glm::vec3 b)
    {
        addVertex(a.x, a.y, a.z);
        addVertex(b.x, b.y, b.z);
    };

    float halfLength = length * 0.5f;

    // ------------------------------------------------------------
    // 1. Circular rings along the cylinder
    // Cylinder axis is along Z.
    // Front/back caps are at z = -halfLength and z = +halfLength.
    // ------------------------------------------------------------
    for (int r = 0; r < rings; ++r)
    {
        float t = static_cast<float>(r) / static_cast<float>(rings - 1);
        float z = -halfLength + t * length;

        float ringRadius = frontRadius + t * (backRadius - frontRadius);

        for (int i = 0; i < segments; ++i)
        {
            float a0 = 2.0f * PI * static_cast<float>(i) / static_cast<float>(segments);
            float a1 = 2.0f * PI * static_cast<float>(i + 1) / static_cast<float>(segments);

            glm::vec3 p0(
                ringRadius * std::cos(a0),
                ringRadius * std::sin(a0),
                z
            );

            glm::vec3 p1(
                ringRadius * std::cos(a1),
                ringRadius * std::sin(a1),
                z
            );

            addLine(p0, p1);
        }
    }

    // ------------------------------------------------------------
    // 2. Longitudinal side lines
    // These run from front ring to back ring.
    // ------------------------------------------------------------
    for (int i = 0; i < segments; ++i)
    {
        float angle = 2.0f * PI * static_cast<float>(i) / static_cast<float>(segments);

        float frontX = frontRadius * std::cos(angle);
        float frontY = frontRadius * std::sin(angle);

        float backX = backRadius * std::cos(angle);
        float backY = backRadius * std::sin(angle);

        glm::vec3 front(frontX, frontY, -halfLength);
        glm::vec3 back (backX,  backY,   halfLength);

        addLine(front, back);
    }

    Mesh mesh;
    mesh.vertexCount = static_cast<int>(vertices.size() / 3);

    glGenVertexArrays(1, &mesh.VAO);
    glGenBuffers(1, &mesh.VBO);

    glBindVertexArray(mesh.VAO);

    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(float),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        reinterpret_cast<void*>(0)
    );

    glEnableVertexAttribArray(0);

    glBindVertexArray(0);

    return mesh;
}


void destroyMesh(const Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
}