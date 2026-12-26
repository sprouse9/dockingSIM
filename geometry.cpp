#include "geometry.h"
#include "socket.h"
#include <stdexcept>

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>


// This limits the helper functions to geometry.cpp. 
// They're implementation details that main.cpp doesn't need to know about.
namespace
{
    constexpr float PI = 3.14159265359f;

    struct CylinderSpec
    {
        float frontRadius;
        float backRadius;
        float length;

        int segments = 48;
        int rings = 8;
    };

    struct CylinderComponent
    {
        CylinderSpec spec;
        glm::mat4 transform{1.0f};
    };

    struct CylinderConnection
    {
        std::string parentID;
        std::string childID;

        SocketName parentSocket;
        SocketName childSocket;

        float insertionDepth = 0.0f;
    };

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



    void addRectangleGridLines(
        std::vector<float>& vertices,
        float width,
        float length,
        int columns,
        int rows,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        if (columns < 1 || rows < 1)
            throw std::invalid_argument("Invalid grid dimensions");

        float halfWidth = width * 0.5f;
        float halfLength = length * 0.5f;

        // Lines running along the Z-axis
        for (int i = 0; i <= columns; ++i)
        {
            float x = -halfWidth +
                    width * static_cast<float>(i) / columns;

            glm::vec3 a(x, 0.0f, -halfLength);
            glm::vec3 b(x, 0.0f,  halfLength);

            addLine(
                vertices,
                glm::vec3(transform * glm::vec4(a, 1.0f)),
                glm::vec3(transform * glm::vec4(b, 1.0f))
            );
        }

        // Lines running along the X-axis
        for (int i = 0; i <= rows; ++i)
        {
            float z = -halfLength +
                    length * static_cast<float>(i) / rows;

            glm::vec3 a(-halfWidth, 0.0f, z);
            glm::vec3 b( halfWidth, 0.0f, z);

            addLine(
                vertices,
                glm::vec3(transform * glm::vec4(a, 1.0f)),
                glm::vec3(transform * glm::vec4(b, 1.0f))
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


    // Overload our socket function
    Socket getCylinderSocket(
        const CylinderSpec& spec,
        SocketName name)
    {
        if ((name == SocketName::PORT ||
            name == SocketName::STBD) &&
            spec.frontRadius != spec.backRadius)
        {
            throw std::invalid_argument(
                "Side sockets on tapered cylinders are not supported"
            );
        }

        return getCylinderSocket(
            spec.frontRadius,
            spec.length,
            name
        );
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




    Mesh uploadIndexedMesh(
        const std::vector<float>& vertices,
        const std::vector<unsigned int>& indices)
    {
        Mesh mesh;

        mesh.vertexCount = static_cast<int>(vertices.size() / 6);
        mesh.indexCount = static_cast<int>(indices.size());

        glGenVertexArrays(1, &mesh.VAO);
        glGenBuffers(1, &mesh.VBO);
        glGenBuffers(1, &mesh.EBO);

        glBindVertexArray(mesh.VAO);

        // Upload vertex coordinates
        glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);

        glBufferData(
            GL_ARRAY_BUFFER,
            vertices.size() * sizeof(float),
            vertices.data(),
            GL_STATIC_DRAW
        );

        // Upload triangle indices
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.EBO);

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(unsigned int),
            indices.data(),
            GL_STATIC_DRAW
        );

 

        // Position attribute
        glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(float),
            nullptr
        );

        glEnableVertexAttribArray(0);

        // Normal attribute
        glVertexAttribPointer(
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(float),
            reinterpret_cast<void*>(3 * sizeof(float))
        );

        glEnableVertexAttribArray(1);

        glBindVertexArray(0);

        return mesh;
    }



    void addIndexedCylinderTriangles(
        std::vector<float>& vertices,
        std::vector<unsigned int>& indices,
        float frontRadius,
        float backRadius,
        float length,
        int segments,
        int rings,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        unsigned int baseVertex =
            static_cast<unsigned int>(vertices.size() / 6);

        float halfLength = length * 0.5f;

        glm::mat3 normalMatrix =
            glm::transpose(glm::inverse(glm::mat3(transform)));


        // Generate vertices

        for (int r = 0; r < rings; ++r)
        {
            float t = static_cast<float>(r) /
                    static_cast<float>(rings - 1);

            float radius = frontRadius +
                        t * (backRadius - frontRadius);

            float z = -halfLength + t * length;

            for (int i = 0; i < segments; ++i)
            {
                float angle = 2.0f * PI *
                            static_cast<float>(i) /
                            static_cast<float>(segments);

                glm::vec3 point(
                    radius * std::cos(angle),
                    radius * std::sin(angle),
                    z
                );

                addVertex(
                    vertices,
                    glm::vec3(transform * glm::vec4(point, 1.0f))
                );

                glm::vec3 normal(
                    std::cos(angle),
                    std::sin(angle),
                    (frontRadius - backRadius) / length
                );

                normal = glm::normalize(normalMatrix * normal);

                addVertex(vertices, normal);

            }
        }

        // Generate triangle indices

        for (int r = 0; r < rings - 1; ++r)
        {
            for (int i = 0; i < segments; ++i)
            {
                int next = (i + 1) % segments;

                unsigned int a = baseVertex + r * segments + i;
                unsigned int b = baseVertex + r * segments + next;

                unsigned int c = baseVertex + (r + 1) * segments + i;
                unsigned int d = baseVertex + (r + 1) * segments + next;

                // First triangle
                indices.push_back(a);
                indices.push_back(b);
                indices.push_back(c);

                // Second triangle
                indices.push_back(b);
                indices.push_back(d);
                indices.push_back(c);
            }
        }
    }

    
    // Overload our cylinder generator
    // Instead of rewriting our existing addIndexedCylinderTriangles() function, 
    // we'll create an overloaded version that accepts a CylinderSpec.

    void addIndexedCylinderTriangles(
        std::vector<float>& vertices,
        std::vector<unsigned int>& indices,
        const CylinderSpec& spec,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        addIndexedCylinderTriangles(
            vertices,
            indices,
            spec.frontRadius,
            spec.backRadius,
            spec.length,
            spec.segments,
            spec.rings,
            transform
        );
    }



    void addIndexedAnnulusTriangles(
        std::vector<float>& vertices,
        std::vector<unsigned int>& indices,
        float innerRadius,
        float outerRadius,
        int segments,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        unsigned int baseVertex =
            static_cast<unsigned int>(vertices.size() / 6);

        glm::mat3 normalMatrix =
            glm::transpose(glm::inverse(glm::mat3(transform)));

        glm::vec3 normal = glm::normalize(
            normalMatrix * glm::vec3(0.0f, 0.0f, 1.0f)
        );

        // Generate inner and outer ring vertices
        for (int i = 0; i < segments; ++i)
        {
            float angle = 2.0f * PI *
                        static_cast<float>(i) / segments;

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

            addVertex(vertices,
                glm::vec3(transform * glm::vec4(inner, 1.0f)));

            addVertex(vertices, normal);

            addVertex(vertices,
                glm::vec3(transform * glm::vec4(outer, 1.0f)));

            addVertex(vertices, normal);
        }

        // Generate triangle indices
        for (int i = 0; i < segments; ++i)
        {
            int next = (i + 1) % segments;

            unsigned int a = baseVertex + 2 * i;
            unsigned int b = baseVertex + 2 * i + 1;
            unsigned int c = baseVertex + 2 * next;
            unsigned int d = baseVertex + 2 * next + 1;

            indices.push_back(a);
            indices.push_back(b);
            indices.push_back(d);

            indices.push_back(a);
            indices.push_back(d);
            indices.push_back(c);
        }
    }


    void addIndexedRectangleTriangles(
        std::vector<float>& vertices,
        std::vector<unsigned int>& indices,
        float width,
        float length,
        int columns = 1,
        int rows = 1,
        const glm::mat4& transform = glm::mat4(1.0f))
    {
        if (columns < 1 || rows < 1)
            throw std::invalid_argument("Invalid rectangle dimensions");

        unsigned int baseVertex =
            static_cast<unsigned int>(vertices.size() / 6);

        float halfWidth = width * 0.5f;
        float halfLength = length * 0.5f;

        glm::mat3 normalMatrix =
            glm::transpose(glm::inverse(glm::mat3(transform)));

        glm::vec3 normal = glm::normalize(
            normalMatrix * glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // Generate grid vertices
        for (int r = 0; r <= rows; ++r)
        {
            float z = -halfLength +
                length * static_cast<float>(r) / rows;

            for (int c = 0; c <= columns; ++c)
            {
                float x = -halfWidth +
                    width * static_cast<float>(c) / columns;

                glm::vec3 point(x, 0.0f, z);

                addVertex(vertices,
                    glm::vec3(transform * glm::vec4(point, 1.0f)));

                addVertex(vertices, normal);
            }
        }

        // Generate triangle indices
        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < columns; ++col)
            {
                unsigned int a =
                    baseVertex + row * (columns + 1) + col;

                unsigned int b = a + 1;
                unsigned int c = a + (columns + 1);
                unsigned int d = c + 1;

                // First triangle
                indices.push_back(a);
                indices.push_back(c);
                indices.push_back(b);

                // Second triangle
                indices.push_back(b);
                indices.push_back(c);
                indices.push_back(d);
            }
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


    Mesh createSpaceStationTriangleMesh()
{
    // Component specifications
    constexpr CylinderSpec parent     {1.5f, 1.5f, 5.0f, 48, 24};
    constexpr CylinderSpec child      {0.5f, 0.5f, 2.0f, 48, 8};
    constexpr CylinderSpec adapter    {0.65f, 0.4f, 0.6f, 48, 2};
    constexpr CylinderSpec sideModule {0.4f, 0.4f, 2.0f, 48, 8};
    constexpr CylinderSpec endCone    {0.5f, parent.frontRadius, 0.6f, 48, 4};

    constexpr float panelWidth = 2.0f;
    constexpr float panelLength = 3.0f;

    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // Component registry
    std::unordered_map<std::string, CylinderComponent> components
    {
        {"core",       {parent}},
        {"aftModule",  {child}},
        {"adapter",    {adapter}},
        {"sideModule", {sideModule}},
        {"endCone",    {endCone}}
    };

    // Component connections
    std::vector<CylinderConnection> connections
    {
        {"adapter", "sideModule",
            SocketName::AFT, SocketName::FWD},

        {"core", "endCone",
            SocketName::FWD, SocketName::AFT},

        {"core", "aftModule",
            SocketName::AFT, SocketName::FWD},

        {"core", "adapter",
            SocketName::STBD, SocketName::FWD,
            calculateInsertionDepth(
                parent.frontRadius,
                adapter.frontRadius
            )}


    };

    // Calculate transformations
    // The root component is already positioned
std::unordered_set<std::string> positioned{"core"};

std::vector<bool> processed(connections.size(), false);

std::size_t remaining = connections.size();

while (remaining > 0)
{
    bool madeProgress = false;

    for (std::size_t i = 0; i < connections.size(); ++i)
    {
        if (processed[i])
            continue;

        const auto& connection = connections[i];

        // Wait until the parent has been positioned
        if (positioned.count(connection.parentID) == 0)
            continue;

        // Prevent duplicate parents or circular connections
        if (positioned.count(connection.childID) != 0)
            throw std::runtime_error("Invalid component hierarchy");

        const auto& p = components.at(connection.parentID);
        auto& c = components.at(connection.childID);

        Socket parentSocket =
            getCylinderSocket(p.spec, connection.parentSocket);

        Socket childSocket =
            getCylinderSocket(c.spec, connection.childSocket);

        parentSocket.position -=
            parentSocket.normal * connection.insertionDepth;

        c.transform = alignSockets(
            p.transform, parentSocket, childSocket
        );

        positioned.insert(connection.childID);

        processed[i] = true;
        --remaining;
        madeProgress = true;
    }

    if (!madeProgress)
        throw std::runtime_error("Unresolved station connections");
}

if (positioned.size() != components.size())
    throw std::runtime_error("Disconnected station components");

    // Generate cylindrical components
    for (const auto& entry : components)
    {
        const auto& component = entry.second;

        addIndexedCylinderTriangles(
            vertices,
            indices,
            component.spec,
            component.transform
        );
    }

    // Connecting annulus
    const auto& core = components.at("core");
    const auto& aftModule = components.at("aftModule");

    Socket parentAft =
        getCylinderSocket(core.spec, SocketName::AFT);

    glm::mat4 annulusTransform =
        core.transform * createSocketTransform(parentAft);

    addIndexedAnnulusTriangles(
        vertices,
        indices,
        aftModule.spec.frontRadius,
        core.spec.backRadius,
        core.spec.segments,
        annulusTransform
    );

    // Solar panel
    const auto& side = components.at("sideModule");

    Socket panelMount =
        getCylinderSocket(side.spec, SocketName::AFT);

    Socket panelFwd
    {
        {0.0f, 0.0f, -panelLength * 0.5f},
        {0.0f, 0.0f, -1.0f},
        {0.0f, 1.0f, 0.0f}
    };

    glm::mat4 panelTransform = alignSockets(
        side.transform,
        panelMount,
        panelFwd
    );

    addIndexedRectangleTriangles(
        vertices,
        indices,
        panelWidth,
        panelLength,
        16,
        24,
        panelTransform
    );

    return uploadIndexedMesh(vertices, indices);
}

    Mesh createISSInspiredStationMesh()
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    // =====================================
    // Cylinder between two arbitrary points
    // =====================================

    auto addTube = [&](
        const glm::vec3& start,
        const glm::vec3& end,
        float frontRadius,
        float backRadius,
        int segments = 48,
        int rings = 8)
    {
        glm::vec3 direction = end - start;
        float length = glm::length(direction);

        if (length < 0.0001f)
            return;

        glm::vec3 zAxis = direction / length;

        glm::vec3 reference =
            std::abs(zAxis.y) > 0.99f
                ? glm::vec3(1, 0, 0)
                : glm::vec3(0, 1, 0);

        glm::vec3 xAxis =
            glm::normalize(glm::cross(reference, zAxis));

        glm::vec3 yAxis = glm::cross(zAxis, xAxis);

        glm::mat4 transform(1.0f);

        transform[0] = glm::vec4(xAxis, 0.0f);
        transform[1] = glm::vec4(yAxis, 0.0f);
        transform[2] = glm::vec4(zAxis, 0.0f);
        transform[3] = glm::vec4((start + end) * 0.5f, 1.0f);

        addIndexedCylinderTriangles(
            vertices, indices,
            frontRadius, backRadius,
            length, segments, rings,
            transform
        );
    };

    // =====================================
    // Structural beam
    // =====================================

    auto addBeam = [&](
        const glm::vec3& start,
        const glm::vec3& end,
        float radius = 0.06f)
    {
        addTube(start, end, radius, radius, 8, 2);
    };

    // =====================================
    // Rectangular panel with perimeter frame
    // =====================================

    auto addPanel = [&](
        float x, float y, float z,
        float width, float length,
        int columns, int rows)
    {
        glm::mat4 transform(1.0f);
        transform[3] = glm::vec4(x, y, z, 1.0f);

        addIndexedRectangleTriangles(
            vertices, indices,
            width, length,
            columns, rows,
            transform
        );

        float hw = width * 0.5f;
        float hl = length * 0.5f;

        glm::vec3 a(x - hw, y, z - hl);
        glm::vec3 b(x + hw, y, z - hl);
        glm::vec3 c(x + hw, y, z + hl);
        glm::vec3 d(x - hw, y, z + hl);

        addBeam(a, b, 0.035f);
        addBeam(b, c, 0.035f);
        addBeam(c, d, 0.035f);
        addBeam(d, a, 0.035f);
    };

    // =====================================
    // Central pressurized module
    // =====================================

    addTube(
        {0, 0, -2.5f},
        {0, 0,  2.5f},
        1.5f, 1.5f, 48, 24
    );

    const float signs[] = {-1.0f, 1.0f};

    // =====================================
    // Forward and aft laboratory modules
    // =====================================

    for (float s : signs)
    {
        // Core endcone
        addTube({0, 0, s * 2.5f},
                {0, 0, s * 3.1f},
                1.5f, 0.75f);

        // Connecting collar
        addTube({0, 0, s * 3.1f},
                {0, 0, s * 3.4f},
                0.75f, 0.75f);

        // Laboratory adapter
        addTube({0, 0, s * 3.4f},
                {0, 0, s * 4.0f},
                0.75f, 1.2f);

        // Laboratory body
        addTube({0, 0, s * 4.0f},
                {0, 0, s * 7.5f},
                1.2f, 1.2f, 48, 16);




        constexpr float portOuterRadius = 0.35f;
        constexpr float portInnerRadius = 0.30f;
        constexpr float hatchRecess = 0.10f;

        // Outer endcone
        addTube({0, 0, s * 7.5f},
                {0, 0, s * 8.1f},
                1.2f, portOuterRadius);

        // Docking collar
        addTube({0, 0, s * 8.1f},
                {0, 0, s * 8.5f},
                portOuterRadius, portOuterRadius);

        // Docking flange
        glm::mat4 flangeTransform(1.0f);

        flangeTransform[0][0] = s;
        flangeTransform[2][2] = s;

        flangeTransform[3] =
            glm::vec4(0, 0, s * 8.5f, 1);

        addIndexedAnnulusTriangles(
            vertices, indices,
            portInnerRadius,
            portOuterRadius,
            48,
            flangeTransform
        );

        // Recessed docking hatch
        glm::mat4 hatchTransform = glm::translate(
            flangeTransform,
            glm::vec3(0.0f, 0.0f, -hatchRecess)
        );

        addIndexedAnnulusTriangles(
            vertices, indices,
            0.0f,
            portInnerRadius,
            48,
            hatchTransform
        );







        // External reinforcement rings
        for (int i = 0; i < 4; ++i)
        {
            float z = 4.3f + i * 0.8f;

            addTube({0, 0, s * z},
                    {0, 0, s * (z + 0.10f)},
                    1.26f, 1.26f, 48, 2);
        }
    }

    // =====================================
    // Perpendicular laboratory modules
    // =====================================

    float insertion = calculateInsertionDepth(1.5f, 0.7f);
    float startX = 1.5f - insertion;

    for (float s : signs)
    {
        addTube({s * startX, 0, -1.0f},
                {s * 2.1f,   0, -1.0f},
                0.7f, 0.45f);

        addTube({s * 2.1f, 0, -1.0f},
                {s * 2.7f, 0, -1.0f},
                0.45f, 0.9f);

        addTube({s * 2.7f, 0, -1.0f},
                {s * 4.8f, 0, -1.0f},
                0.9f, 0.9f, 48, 12);

        addTube({s * 4.8f, 0, -1.0f},
                {s * 5.3f, 0, -1.0f},
                0.9f, 0.35f);
    }

    // =====================================
    // Main structural truss
    // =====================================

    constexpr float trussHalfLength = 12.0f;
    constexpr int bays = 12;
    constexpr float bayLength = 2.0f;

    const glm::vec3 corners[4]
    {
        {0, 1.75f, -0.45f},
        {0, 2.65f, -0.45f},
        {0, 2.65f,  0.45f},
        {0, 1.75f,  0.45f}
    };

    // Four longitudinal rails
    for (int j = 0; j < 4; ++j)
    {
        addBeam(
            corners[j] + glm::vec3(-trussHalfLength, 0, 0),
            corners[j] + glm::vec3( trussHalfLength, 0, 0),
            0.08f
        );
    }

    // Square frames and diagonal braces
    for (int i = 0; i <= bays; ++i)
    {
        float x = -trussHalfLength + i * bayLength;

        for (int j = 0; j < 4; ++j)
        {
            int next = (j + 1) % 4;

            glm::vec3 a = corners[j] + glm::vec3(x, 0, 0);
            glm::vec3 b = corners[next] + glm::vec3(x, 0, 0);

            addBeam(a, b);

            if (i < bays)
            {
                glm::vec3 offset(bayLength, 0, 0);

                if (i % 2 == 0)
                    addBeam(a, b + offset);
                else
                    addBeam(b, a + offset);
            }
        }
    }

    // Connect truss to central module
    for (float s : signs)
    {
        addBeam({s * 0.6f, 1.2f, -0.45f},
                {s * 0.6f, 1.75f, -0.45f}, 0.12f);

        addBeam({s * 0.6f, 1.2f, 0.45f},
                {s * 0.6f, 1.75f, 0.45f}, 0.12f);
    }

    // =====================================
    // Eight solar array wings
    // =====================================

    const float solarMounts[]
    {
        -10.5f, -6.5f, 6.5f, 10.5f
    };

    for (float x : solarMounts)
    {
        for (float s : signs)
        {
            // Mounting bracket
            addBeam({x, 1.75f, s * 0.45f},
                    {x, 2.65f, s * 0.45f}, 0.10f);

            // Central mast
            addBeam({x, 2.2f, s * 0.45f},
                    {x, 2.2f, s * 7.9f}, 0.10f);

            // Solar blanket
            addPanel(
                x, 2.2f, s * 4.4f,
                2.2f, 7.0f,
                12, 32
            );
        }
    }

    // =====================================
    // Four thermal radiators
    // =====================================

    for (float sx : signs)
    {
        for (float sz : signs)
        {
            float x = sx * 3.2f;

            addBeam({x, 1.75f, sz * 0.45f},
                    {x, 2.65f, sz * 0.45f}, 0.08f);

            addBeam({x, 2.2f, sz * 0.45f},
                    {x, 2.2f, sz * 1.8f}, 0.08f);

            addPanel(
                x, 2.2f, sz * 1.8f,
                1.4f, 2.2f,
                4, 12
            );
        }
    }

    return uploadIndexedMesh(vertices, indices);
}

    Mesh createCylinderTriangleMesh(
        float frontRadius,
        float backRadius,
        float length,
        int segments,
        int rings)
    {
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        addIndexedCylinderTriangles(
            vertices,
            indices,
            frontRadius,
            backRadius,
            length,
            segments,
            rings
        );

        return uploadIndexedMesh(vertices, indices);
    }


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




    constexpr float panelWidth = 2.0f;
    constexpr float panelLength = 3.0f;

    // Socket on the perpendicular cylinder
    Socket panelMount = getCylinderSocket(
        sideRadius,
        sideLength,
        SocketName::AFT
    );

    // Socket at the edge of the rectangular panel
    Socket panelFwd
    {
        {0.0f, 0.0f, -panelLength * 0.5f},
        {0.0f, 0.0f, -1.0f},
        {0.0f, 1.0f, 0.0f}
    };

    glm::mat4 panelTransform = alignSockets(
        sideModuleTransform,
        panelMount,
        panelFwd
    );

    addRectangleGridLines(
        vertices,
        panelWidth,
        panelLength,
        16,                  // Columns
        24,                 // Rows
        panelTransform
    );

    return uploadLineMesh(vertices);
}


Mesh createSpacecraftTriangleMesh()
{
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    constexpr CylinderSpec capsule
    {
        0.35f,  // Front radius
        0.95f,  // Back radius
        1.5f,   // Length
        64,     // Segments
        12      // Rings
    };

    glm::mat4 capsuleTransform(1.0f);

    addIndexedCylinderTriangles(
        vertices,
        indices,
        capsule,
        capsuleTransform
    );

    // =====================================
    // Service module
    // =====================================

    constexpr CylinderSpec serviceModule
    {
        capsule.backRadius,  // Front radius
        capsule.backRadius,  // Back radius
        1.8f,                // Length
        64,                  // Segments
        12                   // Rings
    };

    Socket capsuleAft = getCylinderSocket(
        capsule,
        SocketName::AFT
    );

    Socket serviceModuleFwd = getCylinderSocket(
        serviceModule,
        SocketName::FWD
    );

    glm::mat4 serviceModuleTransform = alignSockets(
        capsuleTransform,
        capsuleAft,
        serviceModuleFwd
    );

    addIndexedCylinderTriangles(
        vertices,
        indices,
        serviceModule,
        serviceModuleTransform
    );


// =====================================
// Main engine nozzle
// =====================================

constexpr CylinderSpec nozzle
{
    0.22f,  // Mounting radius
    0.45f,  // Exhaust radius
    0.65f,  // Length
    64,     // Segments
    8       // Rings
};

Socket serviceModuleAft = getCylinderSocket(
    serviceModule,
    SocketName::AFT
);

// Cap the service module with an annulus
glm::mat4 aftCapTransform =
    serviceModuleTransform *
    createSocketTransform(serviceModuleAft);

addIndexedAnnulusTriangles(
    vertices,
    indices,
    nozzle.frontRadius,
    serviceModule.backRadius,
    serviceModule.segments,
    aftCapTransform
);

// Attach the engine nozzle
Socket nozzleFwd = getCylinderSocket(
    nozzle,
    SocketName::FWD
);

glm::mat4 nozzleTransform = alignSockets(
    serviceModuleTransform,
    serviceModuleAft,
    nozzleFwd
);

addIndexedCylinderTriangles(
    vertices,
    indices,
    nozzle,
    nozzleTransform
);

// =====================================
// Solar array wings
// =====================================

constexpr float panelWidth = 2.5f;
constexpr float panelLength = 1.2f;

constexpr int wingCount = 4;

for (int i = 0; i < wingCount; ++i)
{
    float angle = glm::radians(90.0f * i);

    glm::mat4 panelTransform = serviceModuleTransform;

    // Rotate around the service module's Z-axis
    panelTransform = glm::rotate(
        panelTransform,
        angle,
        glm::vec3(0.0f, 0.0f, 1.0f)
    );

    // Move the panel outward from the cylinder
    panelTransform = glm::translate(
        panelTransform,
        glm::vec3(
            serviceModule.frontRadius + panelWidth * 0.5f,
            0.0f,
            0.0f
        )
    );

    // Rotate the panel around its own longitudinal axis
    panelTransform = glm::rotate(
        panelTransform,
        glm::radians(-90.0f),
        glm::vec3(1.0f, 0.0f, 0.0f)
    );

    
    addIndexedRectangleTriangles(
        vertices,
        indices,
        panelWidth,
        panelLength,
        24,     // Columns
        12,     // Rows
        panelTransform
    );
}




// =====================================
// Forward docking collar
// =====================================

constexpr CylinderSpec dockingCollar
{
    capsule.frontRadius,
    capsule.frontRadius,
    0.20f,
    64,
    4
};

constexpr float dockingInnerRadius = 0.30f;

Socket capsuleFwd = getCylinderSocket(
    capsule,
    SocketName::FWD
);

Socket collarAft = getCylinderSocket(
    dockingCollar,
    SocketName::AFT
);

glm::mat4 collarTransform = alignSockets(
    capsuleTransform,
    capsuleFwd,
    collarAft
);

addIndexedCylinderTriangles(
    vertices,
    indices,
    dockingCollar,
    collarTransform
);



Socket collarFwd = getCylinderSocket(
    dockingCollar,
    SocketName::FWD
);

glm::mat4 dockingRingTransform =
    collarTransform *
    createSocketTransform(collarFwd);

addIndexedAnnulusTriangles(
    vertices,
    indices,
    dockingInnerRadius,
    dockingCollar.frontRadius,
    dockingCollar.segments,
    dockingRingTransform
);


// =====================================
// Recessed docking hatch
// =====================================

constexpr float hatchRecess = 0.10f;

glm::mat4 hatchTransform = glm::translate(
    dockingRingTransform,
    glm::vec3(0.0f, 0.0f, -hatchRecess)
);

addIndexedAnnulusTriangles(
    vertices,
    indices,
    0.0f,                // Inner radius
    dockingInnerRadius,  // Outer radius
    dockingCollar.segments,
    hatchTransform
);







    return uploadIndexedMesh(vertices, indices);
}



// =====================================
// Mesh cleanup
// =====================================

void destroyMesh(const Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
    glDeleteBuffers(1, &mesh.EBO);
}