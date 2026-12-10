#include "BitmapFont.h"
#include <string>
#include <vector>
#include <memory>
#include <types/SpriteSheet.h>
#include <Vulkan/VkContext.h>
#include <cstdint>
#include <types/SpriteUV.h>
#include <optional>
#include <cstdio>

BitmapFont::~BitmapFont() {
	this->cleanup();
}

BitmapFont::BitmapFont(
	const std::string& characters,
	uint32_t sheetIndex,
	const std::vector<SpriteUV>& sprites
) {
	printf("characters size: %d", characters.size());
	for (size_t i = 0; i < characters.size(); ++i) {
		if (characters[i] == '\0')
			continue;
		if (characters[i] == '!') printf("%c\n", characters[i]);
		characterMap[characters[i]] = i;
	}
	spriteSheetIndex = sheetIndex;
	this->sprites = sprites;
}

BitmapFont::BitmapFont(
	const std::string& characters,
	uint32_t sheetIndex,
	uint32_t textureWidth,
	uint32_t textureHeight,
	uint32_t spriteWidth,
	uint32_t spriteHeight,
	uint32_t padding,
	uint32_t margin
) {
	for (uint32_t i = 0; i < characters.size(); ++i) {
		if (characters[i] == '\0')
			continue;
		characterMap[characters[i]] = i;
	}
	spriteSheetIndex = sheetIndex;
	this->sprites = generateGridUVs(
		textureWidth,
		textureHeight,
		spriteWidth,
		spriteHeight,
		padding,
		margin
	);
}

void BitmapFont::cleanup() {
	spriteSheetIndex = std::nullopt;
}

std::optional<uint32_t> BitmapFont::getGlyphIndex(
	char c
) const {
	auto it = characterMap.find(c);
	if (it != characterMap.end()) {
		return it->second;
	}
	return std::nullopt;
}

uint32_t BitmapFont::getSpriteSheetIndex() const {
	return this->spriteSheetIndex.value();
}

const std::vector<SpriteUV>& BitmapFont::getUVs() const {
	return this->sprites;
}

