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

DebugOverlay::DebugOverlay(
	VkContext& ctxt,
	SpriteRenderer& renderer
) : ctxt(ctxt), renderer(renderer) {
	//font = std::make_unique<BitmapFont>();
}

DebugOverlay::~DebugOverlay() {
	cleanup();
}


void DebugOverlay::loadFont(
	std::string& path,
	std::vector<SpriteUV> sprites,
	std::string& characters
) {
	std::cout << "CURRENTLY REPLACING FONT" <<
		"DOES NOT REPLACE OLD FONT" << std::endl;
	font.reset();
}

void DebugOverlay::cleanup() {
	font.reset();
}

void DebugOverlay::print(
	const std::string& text,
	glm::vec2 position
) {
	glm::vec2 cursor = position;
	for (char c : text) {
		auto index = font->getGlyphIndex(c);

		if (!index.has_value()) continue;

		instances.push_back(
			SpriteInstance{
				glm::vec3(cursor, 1.0),
				glm::vec2(1.0, 1.0),
				0.0,
				glm::vec4(0, 0, 0, 1.0),
				*index
			}
		);
	}
}

void DebugOverlay::draw() {
	if (instances.empty()) return;

}
