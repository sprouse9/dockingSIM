#include "geometry.h"
#include "socket.h"
#include <stdexcept>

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


    Socket getCylinderSocket(float radius, float length, SocketName name)
    {
        float halfLength = length * 0.5f;

        switch (name)
        {
            case SocketName::FWD:
                return {
                    {0.0f, 0.0f, -halfLength},
                    {0.0f, 0.0f, -1.0f},
                    {0.0f, 1.0f, 0.0f}
                };

            case SocketName::AFT:
                return {
                    {0.0f, 0.0f, halfLength},
                    {0.0f, 0.0f, 1.0f},
                    {0.0f, 1.0f, 0.0f}
                };

            case SocketName::PORT:
                return {
                    {-radius, 0.0f, 0.0f},
                    {-1.0f, 0.0f, 0.0f},
                    {0.0f, 1.0f, 0.0f}
                };

            case SocketName::STBD:
                return {
                    {radius, 0.0f, 0.0f},
                    {1.0f, 0.0f, 0.0f},
                    {0.0f, 1.0f, 0.0f}
                };

        }

        throw std::invalid_argument("Unsupported socket");
    }


    glm::mat4 createSocketTransform(const Socket& socket)
    {
        glm::vec3 z = glm::normalize(socket.normal);

        glm::vec3 x = glm::normalize(
            glm::cross(socket.up, z)
        );

        glm::vec3 y = glm::cross(z, x);

        glm::mat4 transform(1.0f);

        transform[0] = glm::vec4(x, 0.0f);
        transform[1] = glm::vec4(y, 0.0f);
        transform[2] = glm::vec4(z, 0.0f);
        transform[3] = glm::vec4(socket.position, 1.0f);

        return transform;
    }



    glm::mat4 alignSockets(
        const glm::mat4& parentTransform,
        const Socket& parentSocket,
        const Socket& childSocket)
    {
        glm::mat4 parentFrame =
            parentTransform * createSocketTransform(parentSocket);

        glm::mat4 childFrame =
            createSocketTransform(childSocket);

        // Rotate 180 degrees about the socket's Y-axis.
        // This makes the socket normals oppose each other
        // while preserving the clocking direction.
        glm::mat4 matingRotation(1.0f);

        matingRotation[0][0] = -1.0f;
        matingRotation[2][2] = -1.0f;

        return parentFrame *
            matingRotation *
            glm::inverse(childFrame);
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

    float calculateInsertionDepth(
        float parentRadius,
        float connectorRadius)
    {
        return parentRadius - std::sqrt(
            parentRadius * parentRadius -
            connectorRadius * connectorRadius
        );
    }
} // End of anonymous namespace









// =====================================
// Mesh creation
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

// =====================================
// Spacecraft geometry
// =====================================

Mesh createSpaceStationLineMesh()
{
    std::vector<float> vertices;

    constexpr float parentRadius = 1.5f;
    constexpr float parentLength = 5.0f;

    constexpr float childRadius = 0.5f;
    constexpr float childLength = 2.0f;

    constexpr int segments = 48;

    glm::mat4 parentTransform(1.0f);

    // Parent cylinder
    addCylinderLines(
        vertices,
        parentRadius,
        parentRadius,
        parentLength,
        segments,
        8,
        parentTransform
    );

    // Select the sockets
    Socket parentSocket = getCylinderSocket(
        parentRadius,
        parentLength,        
        SocketName::AFT
    );

    Socket childSocket = getCylinderSocket(
        childRadius,
        childLength,
        SocketName::FWD
    );

    // Calculate the child transformation
    glm::mat4 childTransform = alignSockets(
        parentTransform,
        parentSocket,
        childSocket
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

    // Position annulus at parent socket
    glm::mat4 annulusTransform =
        parentTransform * createSocketTransform(parentSocket);

    addAnnulusLines(
        vertices,
        childRadius,
        parentRadius,
        segments,
        annulusTransform
    );

    // =====================================
    // Perpendicular mounting adapter
    // =====================================

    constexpr float adapterBaseRadius = 0.65f;
    constexpr float adapterTipRadius = 0.4f;
    constexpr float adapterLength = 0.6f;

    Socket sideSocket = getCylinderSocket(
        parentRadius,
        parentLength,
        SocketName::STBD
    );

    // Insert the adapter into the parent shell
    float insertionDepth = calculateInsertionDepth(
        parentRadius,
        adapterBaseRadius
    );

    sideSocket.position -= sideSocket.normal * insertionDepth;

    // Align adapter with parent
    Socket adapterFwd = getCylinderSocket(
        adapterBaseRadius,
        adapterLength,
        SocketName::FWD
    );

    glm::mat4 adapterTransform = alignSockets(
        parentTransform,
        sideSocket,
        adapterFwd
    );

    addCylinderLines(
        vertices,
        adapterBaseRadius,
        adapterTipRadius,
        adapterLength,
        48,
        2,
        adapterTransform
    );

    // =====================================
    // Perpendicular child module
    // =====================================

    constexpr float sideRadius = 0.4f;
    constexpr float sideLength = 2.0f;

    Socket adapterAft = getCylinderSocket(
        adapterTipRadius,
        adapterLength,
        SocketName::AFT
    );

    Socket sideModuleFwd = getCylinderSocket(
        sideRadius,
        sideLength,
        SocketName::FWD
    );

    glm::mat4 sideModuleTransform = alignSockets(
        adapterTransform,
        adapterAft,
        sideModuleFwd
    );

    addCylinderLines(
        vertices,
        sideRadius,
        sideRadius,
        sideLength,
        48,
        4,
        sideModuleTransform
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