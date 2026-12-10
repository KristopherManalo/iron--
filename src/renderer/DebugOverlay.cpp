#include "DebugOverlay.h"
#include "SpriteRenderer.h"
#include <Vulkan/VkContext.h>
#include <memory>
#include <types/BitmapFont.h>
#include <string>
#include <vector>
#include <types/SpriteUV.h>
#include <glm/fwd.hpp>
#include <types/SpriteInstance.h>
#include <iostream>
#include <cstdint>
#include <format>

DebugOverlay::DebugOverlay(
	VkContext& ctxt,
	SpriteRenderer& renderer
) : ctxt(ctxt), 
	renderer(renderer) {
}

DebugOverlay::~DebugOverlay() {
	cleanup();
}


void DebugOverlay::loadFont(
	std::string& path,
	std::vector<SpriteUV> sprites,
	std::string& characters
) {
	uint32_t sheetIndex = renderer.loadSpriteSheet(
		path, sprites
	);

	if (font != nullptr) {
		font.reset();
	}

	font = std::make_unique<BitmapFont>(
		characters,
		sheetIndex,
		sprites
	);
}

void DebugOverlay::cleanup() {
	font.reset();
}

void DebugOverlay::print(
	const std::string& text,
	glm::vec2 position
) {
	glm::vec2 cursor = position;
#define SPACE_OFFSET 1.0
#define CHAR_OFFSET 0.6
	for (char c : text) {
		if (c == ' ') {
			cursor = { cursor.x + SPACE_OFFSET, cursor.y };
			continue;
		}

		auto index = font->getGlyphIndex(c);

		if (!index.has_value()) {
			std::cout << std::format("could not find {}", c) << std::endl;
			continue;
		}

		instances.push_back(
			SpriteInstance{
				glm::vec3(cursor, 1.0),
				glm::vec2(1.0, 1.0),
				0.0,
				glm::vec4(0, 0, 0, 1.0),
				*index
			}
		);
		cursor = { cursor.x + CHAR_OFFSET, cursor.y };
	}
}

void DebugOverlay::draw() {
	//if (instances.empty()) return;

	//for (SpriteInstance instance : instances) {
	//	renderer.addSprite(
	//		font->getSpriteSheetIndex(),
	//		instance
	//	);
	//}

	//instances.clear();
	const uint32_t sheetIndex = font->getSpriteSheetIndex();

	for (size_t i = 0; i < instances.size(); ++i) {
		if (i < glyphIDs.size()) {
			
		}
		else {
			glyphIDs.push_back(
				renderer.addSprite(sheetIndex, instances[i])
			);
		}
	}
	while (glyphIDs.size() > instances.size()) {
		renderer.deleteSprite(glyphIDs.back());
		glyphIDs.pop_back();
	}

	instances.clear();
}
