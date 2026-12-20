#include "geometry.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
        int rings,
        const glm::mat4& transform = glm::mat4(1.0f))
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

                addLine(
                    vertices,
                    glm::vec3(transform * glm::vec4(p0, 1.0f)),
                    glm::vec3(transform * glm::vec4(p1, 1.0f))
                );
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

            addLine(
                vertices,
                glm::vec3(transform * glm::vec4(front, 1.0f)),
                glm::vec3(transform * glm::vec4(back, 1.0f))
            );
        }
    }


    // =====================================
    // Annulus generation
    // =====================================

    void addAnnulusLines(
        std::vector<float>& vertices,
        float innerRadius,
        float outerRadius,
        int segments,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        for (int i = 0; i < segments; ++i)
        {
            float angle = 2.0f * PI *
                        static_cast<float>(i) /
                        static_cast<float>(segments);

            glm::vec3 inner(
                innerRadius * std::cos(angle),
                innerRadius * std::sin(angle),
                0.0f
            );

            glm::vec3 outer(
                outerRadius * std::cos(angle),
                outerRadius * std::sin(angle),
                0.0f
            );

            addLine(
                vertices,
                glm::vec3(transform * glm::vec4(inner, 1.0f)),
                glm::vec3(transform * glm::vec4(outer, 1.0f))
            );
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

    constexpr float parentRadius = 1.5f;
    constexpr float parentLength = 5.0f;

    constexpr float childRadius = 0.5f;
    constexpr float childLength = 2.0f;

    constexpr int segments = 48;

    // Parent cylinder
    addCylinderLines(
        vertices,
        parentRadius,
        parentRadius,
        parentLength,
        segments,
        8
    );

    // Child cylinder transformation
    glm::mat4 childTransform = glm::translate(
        glm::mat4(1.0f),
        glm::vec3(
            0.0f,
            0.0f,
            (parentLength + childLength) * 0.5f
        )
    );

    // Child cylinder
    addCylinderLines(
        vertices,
        childRadius,
        childRadius,
        childLength,
        segments,
        4,
        childTransform
    );

    // Annulus transformation
    glm::mat4 annulusTransform = glm::translate(
        glm::mat4(1.0f),
        glm::vec3(0.0f, 0.0f, parentLength * 0.5f)
    );

    // Connect the two rings
    addAnnulusLines(
        vertices,
        childRadius,
        parentRadius,
        segments,
        annulusTransform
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