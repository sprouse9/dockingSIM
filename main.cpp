#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/quaternion.hpp>

#include "mesh.h"
#include "geometry.h"
#include "shader.h"

#include "spacecraft.h"
#include "spacestation.h"

#include <iostream>

#include <vector>
#include <cmath>

/*  Compile and build instructions:

    cmake --build build -j 4

    The -j 4 option permits up to four parallel compilation jobs.

    ./build/dockingSIM

    If a complete reset of the build environment is necessary:o
    rm -rf build
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
    cmake --build build -j 4

    Deleting the build directory also deletes the downloaded dependencies. 
    CMake will retrieve them again during configuration.
*/

constexpr unsigned int SCR_WIDTH  = 1200;
constexpr unsigned int SCR_HEIGHT = 800;


void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window, Spacecraft &ship, float dt);
GLFWwindow* createOpenGLWindow(int width, int height, const char* title);
void updateOrbitCamera(GLFWwindow* window);

Mesh createCylinderLineMesh();
void destroyMesh(const Mesh& mesh);

glm::mat4 createViewMatrix(const glm::vec3& stationPosition);
glm::mat4 createProjectionMatrix(GLFWwindow* window);

void renderMesh(
    const Shader& shader,
    const Mesh& mesh,
    const glm::vec3& position,
    const glm::vec3& rotation
);

void renderTelemetryWindow(const Spacecraft& ship);

glm::mat4 createDockingViewMatrix(const Spacecraft& ship);
glm::mat4 createDockingProjectionMatrix(GLFWwindow* window);

glm::quat cameraOrientation = glm::angleAxis(
    glm::radians(-90.0f),
    glm::vec3(1.0f, 0.0f, 0.0f)
);

float cameraDistance = 30.0f;

bool dockingCamera = false;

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

    Shader lightingShader("shaders/lighting.vert", "shaders/lighting.frag"
);

    //Mesh cylinderMesh = createCylinderLineMesh();
    //Mesh stationMesh = createSpaceStationLineMesh();

    //Mesh stationMesh = createSpaceStationTriangleMesh();
    
    Mesh cylinderMesh = createSpacecraftTriangleMesh();
    Mesh stationMesh = createISSInspiredStationMesh();


    Spacecraft ship;
    ship.position = glm::vec3(0.0f, 0.0f, 0.0f);        // initialize the ship's position;
    //ship.rotation = glm::vec3(0.0f, glm::radians(25.0f), 0.0f);

    Spacestation station;
    station.position = glm::vec3(0.0f, 0.0f, -15.0f);

    float lastFrame = 0.0f;
    bool wireframe = false;



    // Beginner mode initial configuration

    constexpr float initialDockingDistance = 10.0f;
    constexpr float stationPortZ = 8.5f;
    constexpr float shipPortZ = -0.95f;

    ship.rotation = glm::vec3(0.0f);
    station.rotation = glm::vec3(0.0f);

    ship.velocity = glm::vec3(0.0f);
    ship.angularVelocity = glm::vec3(0.0f);

    ship.position = station.position + glm::vec3(
        0.0f,
        0.0f,
        stationPortZ + initialDockingDistance - shipPortZ
    );



    // -------------------------
    // ImGui setup
    // -------------------------
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    (void)io;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 150");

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

        updateOrbitCamera(window);

        ship.update(deltaTime);
        station.update(deltaTime);


        // -------------------------
        // Render
        // -------------------------
        glClearColor(0.10f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //glm::mat4 view = createViewMatrix(station.position);
        //glm::mat4 projection = createProjectionMatrix(window);
        glm::mat4 view = dockingCamera
            ? createDockingViewMatrix(ship)
            : createViewMatrix(station.position);

        glm::mat4 projection = dockingCamera
            ? createDockingProjectionMatrix(window)
            : createProjectionMatrix(window);

        // Select shader based on rendering mode
        Shader& sceneShader = wireframe ? shader : lightingShader;

        sceneShader.use();

        sceneShader.setMat4("view", view);
        sceneShader.setMat4("projection", projection);

        if (!wireframe)
        {
            sceneShader.setVec3(
                "lightDirection",
                glm::vec3(-1.0f, 2.0f, -3.0f)
            );
        }

        glPolygonMode(
            GL_FRONT_AND_BACK,
            wireframe ? GL_LINE : GL_FILL
        );

        // Render spacecraft
        if (!dockingCamera)
       {
            renderMesh(
                sceneShader,
                cylinderMesh,
                ship.position,
                ship.rotation
            );
        }

        renderMesh(
            sceneShader,
            cylinderMesh,
            ship.position,
            ship.rotation
        );

        // Render space station
        renderMesh(
            sceneShader,
            stationMesh,
            station.position,
            station.rotation
        );

        // Restore fill mode before rendering ImGui
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // -------------------------
        // ImGui
        // -------------------------
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Rendering");
            ImGui::Checkbox("Wireframe", &wireframe);
            ImGui::Checkbox("Docking Camera", &dockingCamera);
        ImGui::End();

        renderTelemetryWindow(ship);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    destroyMesh(cylinderMesh);
    destroyMesh(stationMesh);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}


glm::mat4 createDockingProjectionMatrix(GLFWwindow* window)
{
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    float aspect = static_cast<float>(width) /
                   static_cast<float>(height > 0 ? height : 1);

    return glm::perspective(
        glm::radians(60.0f),
        aspect,
        0.01f,
        200.0f
    );
}

glm::mat4 createDockingViewMatrix(const Spacecraft& ship)
{
    glm::mat4 transform(1.0f);

    transform = glm::translate(transform, ship.position);

    transform = glm::rotate(transform, ship.rotation.x,
                            glm::vec3(1, 0, 0));

    transform = glm::rotate(transform, ship.rotation.y,
                            glm::vec3(0, 1, 0));

    transform = glm::rotate(transform, ship.rotation.z,
                            glm::vec3(0, 0, 1));

    glm::vec3 eye = glm::vec3(
        transform * glm::vec4(0, 0, -0.20f, 1)
    );

    glm::vec3 forward = glm::vec3(
        transform * glm::vec4(0, 0, -1, 0)
    );

    glm::vec3 up = glm::vec3(
        transform * glm::vec4(0, 1, 0, 0)
    );

    return glm::lookAt(eye, eye + forward, up);
}


glm::mat4 createViewMatrix(const glm::vec3& stationPosition)
{
    glm::vec3 offset = cameraOrientation *
        glm::vec3(0.0f, 0.0f, cameraDistance);

    glm::vec3 up = cameraOrientation *
        glm::vec3(0.0f, 1.0f, 0.0f);

    return glm::lookAt(
        stationPosition + offset,
        stationPosition,
        up
    );
}

glm::mat4 createProjectionMatrix(GLFWwindow* window)
{
    int width, height;

    glfwGetFramebufferSize(window, &width, &height);

    float aspect = (height > 0 && width > 0)
        ? static_cast<float>(width) / height
        : 1.0f;

    float halfHeight = 17.0f;
    float halfWidth = halfHeight * aspect;

    return glm::ortho(
        -halfWidth,
         halfWidth,
        -halfHeight,
         halfHeight,
         0.1f,
         100.0f
    );
}



// Slow rotation so you can inspect the cylinder.
// model = glm::rotate(
//     model,
//     timeSeconds * glm::radians(25.0f),
//     glm::vec3(0.3f, 1.0f, 0.0f)
// );

void renderMesh(
    const Shader& shader,
    const Mesh& mesh,
    const glm::vec3& position,
    const glm::vec3& rotation)
{
    glm::mat4 model = glm::mat4(1.0f);

    model = glm::translate(model, position);
    
    // model = glm::rotate(
    //     model,
    //     glm::radians(-60.0f),
    //     glm::vec3(0.3f, 1.0f, 0.0f)
    // );

  

    model = glm::rotate(model, rotation.x, glm::vec3(1, 0, 0));
    model = glm::rotate(model, rotation.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, rotation.z, glm::vec3(0, 0, 1));

    shader.setMat4("model", model);

    glBindVertexArray(mesh.VAO);

    shader.setVec3("faceColor", glm::vec3(0.25f, 0.85f, 1.0f));

    if (mesh.EBO != 0)
    {
        glDrawElements(
            GL_TRIANGLES,
            mesh.indexCount,
            GL_UNSIGNED_INT,
            nullptr
        );
    }
    else
    {
        glDrawArrays(
            GL_LINES,
            0,
            mesh.vertexCount
        );
    }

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

void renderTelemetryWindow(const Spacecraft& ship)
{
    float speed = glm::length(ship.velocity);

    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.35f);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings;

    ImGui::Begin("Telemetry", nullptr, flags);

    ImGui::Text("Speed: %.3f m/s", speed);
    ImGui::Separator();

    ImGui::Text("Velocity X: %.3f", ship.velocity.x);
    ImGui::Text("Velocity Y: %.3f", ship.velocity.y);
    ImGui::Text("Velocity Z: %.3f", ship.velocity.z);

    ImGui::Separator();

    ImGui::Text("Position X: %.3f", ship.position.x);
    ImGui::Text("Position Y: %.3f", ship.position.y);
    ImGui::Text("Position Z: %.3f", ship.position.z);

    ImGui::End();
}

void updateOrbitCamera(GLFWwindow* window)
{
    static double lastX = 0.0;
    static double lastY = 0.0;
    static bool dragging = false;

    double x, y;

    glfwGetCursorPos(window, &x, &y);

    // Traditional mouse
    bool rightMouse =
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)
        == GLFW_PRESS;

    // Trackpad alternative
    bool leftMouse =
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT)
        == GLFW_PRESS;

    bool shift =
        glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS;

    bool orbiting = rightMouse || (shift && leftMouse);

    if (orbiting && !ImGui::GetIO().WantCaptureMouse)
    {
        if (dragging)
        {
            float dx = static_cast<float>(x - lastX);
            float dy = static_cast<float>(y - lastY);

            glm::quat horizontalRotation = glm::angleAxis(
                glm::radians(-dx * 0.25f),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            glm::quat verticalRotation = glm::angleAxis(
                glm::radians(-dy * 0.25f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );

            cameraOrientation = glm::normalize(
                cameraOrientation *
                horizontalRotation *
                verticalRotation
            );
        }

        dragging = true;
    }
    else
    {
        dragging = false;
    }

    lastX = x;
    lastY = y;
}