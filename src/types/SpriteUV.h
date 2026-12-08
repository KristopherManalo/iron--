#pragma once

#include <glm/glm.hpp>
#include <glm/fwd.hpp>
#include <cstdint>
#include <stdexcept>
#include <vector>

struct SpriteUV {
	glm::vec2 min;
	glm::vec2 max;

    bool operator==(const SpriteUV&) const = default;
};

/// @brief Generates std::vector<SpriteUV>
/// Requires each dimension of each sprite to be
/// equivalent.
/// @param textureWidth Width of sheet.
/// @param textureHeight Height of sheet.
/// @param spriteWidth Width of sprite.
/// @param spriteHeight Height of sprite.
/// @param padding Padding around each sprite.
/// @param margin Margin to edge.
/// @return Populated data vector of SpriteUV.
std::vector<SpriteUV> generateGridUVs(
    uint32_t textureWidth,
    uint32_t textureHeight,
    uint32_t spriteWidth,
    uint32_t spriteHeight,
    uint32_t padding = 2,
    uint32_t margin = 0
);

