#include "SpriteUV.h"

#include <vector>
#include <cstdint>
#include <stdexcept>

std::vector<SpriteUV> generateGridUVs(
    uint32_t textureWidth,
    uint32_t textureHeight,
    uint32_t spriteWidth,
    uint32_t spriteHeight,
    uint32_t padding,
    uint32_t margin
) {
    if (textureWidth == 0 || textureHeight == 0 ||
        spriteWidth == 0 || spriteHeight == 0) {
        throw std::invalid_argument("Texture and sprite dimensions must be nonzero");
    }

    const uint32_t availableWidth = textureWidth - 2 * margin;
    const uint32_t availableHeight = textureHeight - 2 * margin;

    if (availableWidth < spriteWidth || availableHeight < spriteHeight) {
        throw std::invalid_argument("Sprites do not fit inside texture");
    }

    const uint32_t columns =
        (textureWidth - 2 * margin) / (spriteWidth + 2 * padding);

    const uint32_t rows =
        (textureHeight - 2 * margin) / (spriteHeight + 2 * padding);

    std::vector<SpriteUV> uvs;
    uvs.reserve(columns * rows);

    for (uint32_t y = 0; y < rows; ++y) {
        for (uint32_t x = 0; x < columns; ++x) {
            const uint32_t pixelX = margin + padding + x * (spriteWidth + 2 * padding);
            const uint32_t pixelY = margin + padding + y * (spriteHeight + 2 * padding);

            const glm::vec2 uvMin = {
                static_cast<float>(pixelX) / textureWidth,
                static_cast<float>(pixelY) / textureHeight
            };

            const glm::vec2 uvMax = {
                static_cast<float>(pixelX + spriteWidth) / textureWidth,
                static_cast<float>(pixelY + spriteHeight) / textureHeight
            };

            uvs.push_back({ uvMin, uvMax });
        }
    }

    return uvs;
}