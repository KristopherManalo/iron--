#pragma once

#include "glm/glm.hpp"
#include <glm/fwd.hpp>

// Uniform buffer for World3d (billboard) sprites. Mirrors CameraUBO
// but carries the camera's world-space right/up axes so the vertex
// shader can build billboards facing the camera. vec4 (w unused,
// kept 0) preserves 16-byte alignment and avoids padding ambiguity
// between C++ and Slang.
struct Camera3dUBO {
	glm::mat4 view;
	glm::mat4 projection;
	glm::vec4 right;
	glm::vec4 up;
};
