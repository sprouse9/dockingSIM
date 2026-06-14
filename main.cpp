#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "shader.h"
#include "spacecraft.h"

#include <iostream>

#include <vector>
#include <cmath>

// ------------------------------------------------------------
// OpenGL boilerplate starter
// ------------------------------------------------------------
// This file is intentionally small and reusable.
// Project-specific code should usually go in:
//   1. createGeometry()
//   2. update()
//   3. renderScene()
//
// Current demo: one colored cube with an MVP matrix.
// ------------------------------------------------------------

constexpr unsigned int SCR_WIDTH  = 640;
constexpr unsigned int SCR_HEIGHT = 480;

struct Mesh
{
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    int vertexCount = 0;
};

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window, Spacecraft &ship, float dt);
GLFWwindow* createOpenGLWindow(int width, int height, const char* title);

Mesh createCylinderLineMesh();
void destroyMesh(const Mesh& mesh);

glm::mat4 createViewMatrix();
glm::mat4 createProjectionMatrix(GLFWwindow* window);
void renderScene(const Shader& shader, const Mesh& cylinderMesh, const Spacecraft& ship);

int main()
{
    GLFWwindow* window = createOpenGLWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Docking Simulator"
    );

    if (!window)
        return 1;

    Shader shader("shaders/basic.vert", "shaders/basic.frag");
    Mesh cylinderMesh = createCylinderLineMesh();


    Spacecraft ship;
    // initialize the ship's position;
    ship.position = glm::vec3(0.0f, 0.0f, 0.0f);
    //ship.rotation = glm::vec3(0.0f, glm::radians(25.0f), 0.0f);

    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        // -------------------------
        // Per-frame timing
        // -------------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // -------------------------
        // Input
        // -------------------------
        processInput(window, ship, deltaTime);

        ship.update(deltaTime);

        // -------------------------
        // Render
        // -------------------------
        glClearColor(0.10f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        glm::mat4 view = createViewMatrix();
        glm::mat4 projection = createProjectionMatrix(window);

        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        renderScene(shader, cylinderMesh, ship);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    destroyMesh(cylinderMesh);

    glfwTerminate();
    return 0;
}

Mesh createCylinderLineMesh()
{
    constexpr int segments = 48;     // circle smoothness
    constexpr int rings = 6;         // rings along cylinder length
    constexpr float radius = 0.5f;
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

        for (int i = 0; i < segments; ++i)
        {
            float a0 = 2.0f * PI * static_cast<float>(i) / static_cast<float>(segments);
            float a1 = 2.0f * PI * static_cast<float>(i + 1) / static_cast<float>(segments);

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

        float x = radius * std::cos(angle);
        float y = radius * std::sin(angle);

        glm::vec3 front(x, y, -halfLength);
        glm::vec3 back (x, y,  halfLength);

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

glm::mat4 createViewMatrix()
{
    glm::mat4 view(1.0f);

    // Move the camera backward.
    view = glm::translate(view, glm::vec3(0.0f, 0.0f, -3.0f));

    return view;
}

glm::mat4 createProjectionMatrix(GLFWwindow* window)
{
    int framebufferWidth = 0;
    int framebufferHeight = 0;

    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);

    if (framebufferHeight == 0)
        framebufferHeight = 1;

    float aspect = static_cast<float>(framebufferWidth) /
                   static_cast<float>(framebufferHeight);

    return glm::perspective(
        glm::radians(45.0f),
        aspect,
        0.1f,
        100.0f
    );
}

void renderScene(const Shader& shader, const Mesh& cylinderMesh, const Spacecraft& ship)
{
    // Slow rotation so you can inspect the cylinder.
    // model = glm::rotate(
    //     model,
    //     timeSeconds * glm::radians(25.0f),
    //     glm::vec3(0.3f, 1.0f, 0.0f)
    // );

    // model = glm::rotate(model,   glm::radians(25.0f),   glm::vec3(0.3f, 1.0f, 0.0f) );

    glm::mat4 model = glm::mat4(1.0f);

    model = glm::translate(model, ship.position);

    model = glm::rotate(model, ship.rotation.x, glm::vec3(1, 0, 0));
    model = glm::rotate(model, ship.rotation.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, ship.rotation.z, glm::vec3(0, 0, 1));

    shader.setMat4("model", model);

    glBindVertexArray(cylinderMesh.VAO);

    // Cyan/blue simulator-style line color.
    shader.setVec3("faceColor", glm::vec3(0.25f, 0.85f, 1.0f));

    glDrawArrays(GL_LINES, 0, cylinderMesh.vertexCount);

    glBindVertexArray(0);
}


void processInput(GLFWwindow* window, Spacecraft &ship, float dt)
{
    const float thrustAccel = 0.5f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        ship.velocity.z -= thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        ship.velocity.z += thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        ship.velocity.x -= thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        ship.velocity.x += thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        ship.velocity.y += thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS)
        ship.velocity.y -= thrustAccel * dt;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    (void)window;

    if (height == 0)
        height = 1;

    glViewport(0, 0, width, height);
}

GLFWwindow* createOpenGLWindow(int width, int height, const char* title)
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return nullptr;
    }

    // macOS supports OpenGL 4.1 Core Profile.
    // This also works fine as a conservative target on Windows/Linux.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    std::cout << "Apple computer detected\n";
#endif

    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* window = glfwCreateWindow(width, height, title, nullptr, nullptr);

    if (!window)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return nullptr;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD\n";
        glfwTerminate();
        return nullptr;
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << "\n";
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << "\n";
    std::cout << "Framebuffer: "
              << framebufferWidth << " x " << framebufferHeight << "\n";

    return window;
}
