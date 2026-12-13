#pragma once

#include "glm/glm.hpp"
#include <glm/fwd.hpp>

struct CameraUBO {
	glm::mat4 view;
	glm::mat4 projection;
};
