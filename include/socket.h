#pragma once

#include <glm/glm.hpp>

enum class SocketName
{
    FWD,
    AFT
};

struct Socket
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 up;
};