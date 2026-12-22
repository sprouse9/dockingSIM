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
        std::vector<float> vertices;
        std::vector<unsigned int> indices;

        constexpr float parentRadius = 1.5f;
        constexpr float parentLength = 5.0f;

        constexpr float childRadius = 0.5f;
        constexpr float childLength = 2.0f;

        constexpr int segments = 48;

        glm::mat4 parentTransform(1.0f);

        // =====================================
        // Parent cylinder
        // =====================================
        addIndexedCylinderTriangles(
            vertices,
            indices,
            parentRadius,
            parentRadius,
            parentLength,
            segments,
            24,
            parentTransform
        );

        // Select attachment sockets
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

        // Calculate child transform
        glm::mat4 childTransform = alignSockets(
            parentTransform,
            parentSocket,
            childSocket
        );


        // =====================================
        // Forward endcone
        // =====================================

        constexpr float endConeRadius = 0.5f;
        constexpr float endConeLength = 0.6f;

        // Forward socket of the parent cylinder
        Socket parentFwd = getCylinderSocket(
            parentRadius,
            parentLength,
            SocketName::FWD
        );

        // Aft socket of the endcone
        Socket endConeAft = getCylinderSocket(
            parentRadius,
            endConeLength,
            SocketName::AFT
        );

        // Calculate the endcone transformation
        glm::mat4 endConeTransform = alignSockets(
            parentTransform,
            parentFwd,
            endConeAft
        );

        // Generate the tapered end section
        addIndexedCylinderTriangles(
            vertices,
            indices,
            endConeRadius,
            parentRadius,
            endConeLength,
            segments,
            4,
            endConeTransform
        );




        // =====================================
        // Child cylinder
        // =====================================
        addIndexedCylinderTriangles(
            vertices,
            indices,
            childRadius,
            childRadius,
            childLength,
            segments,
            8,
            childTransform
        );

        // Annulus connecting the cylinders
        glm::mat4 annulusTransform =
            parentTransform * createSocketTransform(parentSocket);

        addIndexedAnnulusTriangles(
            vertices,
            indices,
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

        // Insert the adapter into the curved parent shell
        float insertionDepth = calculateInsertionDepth(
            parentRadius,
            adapterBaseRadius
        );

        sideSocket.position -= sideSocket.normal * insertionDepth;

        // Select the adapter's forward socket
        Socket adapterFwd = getCylinderSocket(
            adapterBaseRadius,
            adapterLength,
            SocketName::FWD
        );

        // Calculate the adapter transformation
        glm::mat4 adapterTransform = alignSockets(
            parentTransform,
            sideSocket,
            adapterFwd
        );

        // Generate the tapered adapter
        addIndexedCylinderTriangles(
            vertices,
            indices,
            adapterBaseRadius,
            adapterTipRadius,
            adapterLength,
            segments,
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

        // Calculate the side module transformation
        glm::mat4 sideModuleTransform = alignSockets(
            adapterTransform,
            adapterAft,
            sideModuleFwd
        );

        // Generate the perpendicular cylinder
        addIndexedCylinderTriangles(
            vertices,
            indices,
            sideRadius,
            sideRadius,
            sideLength,
            segments,
            8,
            sideModuleTransform
        );

        // =====================================
        // Solar panel
        // =====================================

        constexpr float panelWidth = 2.0f;
        constexpr float panelLength = 3.0f;

        // Socket on the perpendicular cylinder
        Socket panelMount = getCylinderSocket(
            sideRadius,
            sideLength,
            SocketName::AFT
        );

        // Socket at the forward edge of the panel
        Socket panelFwd
        {
            {0.0f, 0.0f, -panelLength * 0.5f},
            {0.0f, 0.0f, -1.0f},
            {0.0f, 1.0f, 0.0f}
        };

        // Align the panel with the perpendicular cylinder
        glm::mat4 panelTransform = alignSockets(
            sideModuleTransform,
            panelMount,
            panelFwd
        );

        addIndexedRectangleTriangles(
            vertices,
            indices,
            panelWidth,
            panelLength,
            16,                  // Columns
            24,                  // Rows
            panelTransform
        );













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


// =====================================
// Mesh cleanup
// =====================================

void destroyMesh(const Mesh& mesh)
{
    glDeleteVertexArrays(1, &mesh.VAO);
    glDeleteBuffers(1, &mesh.VBO);
    glDeleteBuffers(1, &mesh.EBO);
}