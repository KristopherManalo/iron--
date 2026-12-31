#pragma once

#include <GLFW/glfw3.h>
#include <span>

struct ApplicationContext {
    std::span<const bool, GLFW_KEY_LAST + 1> keys;
};