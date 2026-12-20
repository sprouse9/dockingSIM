#include "geometry.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <cmath>


// This limits the helper functions to geometry.cpp. 
// They're implementation details that main.cpp doesn't need to know about.
namespace
{
    constexpr float PI = 3.14159265359f;

    // =====================================
    // Basic geometry helpers
    // =====================================

    void addVertex(
        std::vector<float>& vertices,
        const glm::vec3& point)
    {
        vertices.push_back(point.x);
        vertices.push_back(point.y);
        vertices.push_back(point.z);
    }

    void addLine(
        std::vector<float>& vertices,
        const glm::vec3& a,
        const glm::vec3& b)
    {
        addVertex(vertices, a);
        addVertex(vertices, b);
    }

    // =====================================
    // Cylinder / truncated cone generation
    // =====================================

    void addCylinderLines(
        std::vector<float>& vertices,
        float frontRadius,
        float backRadius,
        float length,
        int segments,
        int rings)
    {
        float halfLength = length * 0.5f;

        // Circular rings along the Z-axis

        for (int r = 0; r < rings; ++r)
        {
            float t = static_cast<float>(r) /
                      static_cast<float>(rings - 1);

            float z = -halfLength + t * length;

            float radius = frontRadius +
                           t * (backRadius - frontRadius);

            for (int i = 0; i < segments; ++i)
            {
                float a0 = 2.0f * PI *
                           static_cast<float>(i) /
                           static_cast<float>(segments);

                float a1 = 2.0f * PI *
                           static_cast<float>(i + 1) /
                           static_cast<float>(segments);

                glm::vec3 p0(
                    radius * std::cos(a0),
                    radius * std::sin(a0),
                    z
                );

                glm::vec3 p1(
                    radius * std::cos(a1),
                    radius * std::sin(a1),
                    z
                );

                addLine(vertices, p0, p1);
            }
        }

        // Longitudinal side lines

        for (int i = 0; i < segments; ++i)
        {
            float angle = 2.0f * PI *
                          static_cast<float>(i) /
                          static_cast<float>(segments);

            glm::vec3 front(
                frontRadius * std::cos(angle),
                frontRadius * std::sin(angle),
                -halfLength
            );

            glm::vec3 back(
                backRadius * std::cos(angle),
                backRadius * std::sin(angle),
                halfLength
            );

            addLine(vertices, front, back);
        }
    }

    // =====================================
    // Upload geometry to GPU
    // =====================================

    Mesh uploadLineMesh(
        const std::vector<float>& vertices)
    {
        Mesh mesh;

        mesh.vertexCount =
            static_cast<int>(vertices.size() / 3);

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
            nullptr
        );

        glEnableVertexAttribArray(0);

        glBindVertexArray(0);

        return mesh;
    }
}

// =====================================
// Spacecraft geometry
// =====================================

Mesh createCylinderLineMesh()
{
    constexpr int segments = 48;
    constexpr int rings = 4;

    constexpr float frontRadius = 0.15f;
    constexpr float backRadius = 0.60f;
    constexpr float length = 1.5f;

    std::vector<float> vertices;

    addCylinderLines(
        vertices,
        frontRadius,
        backRadius,
        length,
        segments,
        rings
    );

    return uploadLineMesh(vertices);
}


Mesh createSpaceStationLineMesh()
{
    std::vector<float> vertices;

    addCylinderLines(
        vertices,
        1.5f,   // Front radius
        1.5f,   // Back radius
        5.0f,   // Length
        48,     // Segments
        8       // Rings
    );

    return uploadLineMesh(vertices);
}


// =====================================
// Mesh cleanup
// =====================================

void destroyMesh(const Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
}