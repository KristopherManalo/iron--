#pragma once

#include <GLFW/glfw3.h>
#include <span>

struct UserInput {
    //bool keys[GLFW_KEY_LAST + 1];
    std::span<const bool, GLFW_KEY_LAST + 1> keys;
};