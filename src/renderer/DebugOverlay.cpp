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
#include <types/SpriteSheet.h>
#include <stdexcept>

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
		path, 
		sprites,
		RenderSpace::Screen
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
#define SPACE_OFFSET 50.0
#define CHAR_OFFSET 50.0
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
				glm::vec3(cursor, 0.0f),
				glm::vec2(100.0f, 100.0f),
				0.0f,
				glm::vec4(0.0f, 0.0f, 0.0f, 1.0f),
				*index
			}
		);
		cursor = { cursor.x + CHAR_OFFSET, cursor.y };
	}
}

void DebugOverlay::draw() {
	const uint32_t sheetIndex = font->getSpriteSheetIndex();

	for (size_t i = 0; i < instances.size(); ++i) {
		if (i < glyphIDs.size()) {
			SpriteInstance* sprite = renderer.getSprite(glyphIDs[i]);
			if (!sprite) {
				throw std::runtime_error(
					"DebugOverlay: failed to retrieve sprite"
				);
			}
			if (sprite) {
				*sprite = instances[i];
			}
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

	//std::cout
	//	<< "Overlay instances: " << instances.size()
	//	<< ", tracked glyph IDs: " << glyphIDs.size()
	//	<< ", font sheet sprites: "
	//	<< renderer.getBatch(font->getSpriteSheetIndex())->size()
	//	<< '\n';

	instances.clear();
}

//void DebugOverlay::draw() {
//	const uint32_t sheetIndex = font->getSpriteSheetIndex();
//
//	for (const auto& instance : instances) {
//		renderer.addSprite(sheetIndex, instance);
//	}
//
//	instances.clear();
//}

uint32_t DebugOverlay::getSheetIndex() const {
	return font->getSpriteSheetIndex();
}
