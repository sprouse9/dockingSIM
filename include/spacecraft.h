// Spacecraft.h
#pragma once

#include <glm/glm.hpp>

struct Spacecraft
{
    glm::vec3 position{0.0f};
    glm::vec3 velocity{0.0f};

    // Euler angles for now: pitch, yaw, roll
    glm::vec3 rotation{0.0f};
    glm::vec3 angularVelocity{0.0f};

    float mass{1.0f};

    void update(float dt)
    {
        position += velocity * dt;
        rotation += angularVelocity * dt;
    }

    void applyAcceleration(const glm::vec3& acceleration, float dt)
    {
        velocity += acceleration * dt;
    }

    void applyAngularAcceleration(const glm::vec3& angularAcceleration, float dt)
    {
        angularVelocity += angularAcceleration * dt;
    }
};