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
#include <ranges>
#include <vulkan/vulkan_core.h>


DebugOverlay::DebugOverlay(
	VkContext& ctxt,
	SpriteRenderer& renderer
) : ctxt(ctxt), 
	renderer(renderer) {
	//for (size_t i = 0; i < ROW_NUMBERS	; ++i) {
	//	rows[i] = i*rowHeight;
	//}
	rows.resize(ROW_NUMBERS);
	for (size_t i = 0; i < rows.size(); ++i) {
		rows[i] = DebugRow{
			.leftCursor = leftMargin,
			.rightCursor = 720.0f - rightMargin,
			.yPosition = i * rowHeight + DEBUG_CHAR_HEIGHT
		};
	}
	this;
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
		//RenderSpace::Screen,
		100000
	);

	if (font != nullptr) {
		font.reset();
	}

	font = std::make_unique<BitmapFont>(
		characters,
		sheetIndex,
		sprites
	);

	overlayInstanceIndex 
		= *renderer.addInstanceCollection(
			sheetIndex, 
			RenderSpace::Screen
		);
}

void DebugOverlay::cleanup() {
	font.reset();
}

void DebugOverlay::recreateRows() {
	rows.resize(ROW_NUMBERS);
	//std::cout << "Extent width = " << ctxt.getSwapChainExtent().width << std::endl;
	for (size_t i = 0; i < rows.size(); ++i) {
		rows[i] = DebugRow{
			.leftCursor = leftMargin,
			.rightCursor = extent.width - rightMargin,
			.yPosition = i * rowHeight + DEBUG_CHAR_HEIGHT
		};
	}
}

void DebugOverlay::resize(VkExtent2D newExtent) {
#ifndef NDEBUG
	std::cout << std::format("newExtent: {}, {}\n", newExtent.width, newExtent.height);
#endif // !NDEBUG
	extent = newExtent;
	recreateRows();
}

void DebugOverlay::print(
	const std::string& text,
	glm::vec2 position,
	glm::vec4 color
) {
	glm::vec2 cursor = position;
	for (char c : text) {
		if (c == ' ') {
			cursor = { cursor.x + DEBUG_SPACE_OFFSET, cursor.y };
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
				glm::vec2(DEBUG_CHAR_WIDTH, DEBUG_CHAR_HEIGHT),
				0.0f,
				color,
				*index
			}
		);
		cursor = { cursor.x + DEBUG_CHAR_OFFSET, cursor.y };
	}
}

void DebugOverlay::printLeft(
	const std::string& text,
	int row,
	glm::vec4 color
) {
	for (char c : text) {
		if (c == ' ') {
			rows[row].leftCursor += DEBUG_SPACE_OFFSET;
			continue;
		}
		auto index = font->getGlyphIndex(c);
		if (!index.has_value()) {
			std::cout << std::format("could not find {}", c) << std::endl;
			continue;
		}
		instances.push_back(
			SpriteInstance{
				glm::vec3(rows[row].leftCursor, rows[row].yPosition, 0.0f),
				glm::vec2(DEBUG_CHAR_WIDTH, DEBUG_CHAR_HEIGHT),
				0.0f,
				color,
				*index
			}
		);
		rows[row].leftCursor += DEBUG_CHAR_OFFSET;
	}
}

void DebugOverlay::printRight(
	const std::string& text,
	int row,
	glm::vec4 color
) {
	//std::cout
	//	<< "Swapchain extent: "
	//	<< ctxt.getSwapChainExtent().width << "x"
	//	<< ctxt.getSwapChainExtent().height
	//	<< "\nRight cursor: " << rows[row].rightCursor
	//	<< "\nScreen projection width: " << "idk"
	//	<< std::endl;
	for (char c : text | std::views::reverse) {
		if (c == ' ') {
			rows[row].rightCursor -= DEBUG_SPACE_OFFSET;
			continue;
		}
		auto index = font->getGlyphIndex(c);
		if (!index.has_value()) {
			std::cout << std::format("could not find {}", c) << std::endl;
			continue;
		}
		instances.push_back(
			SpriteInstance{
				glm::vec3(rows[row].rightCursor, rows[row].yPosition, 0.0f),
				glm::vec2(DEBUG_CHAR_WIDTH, DEBUG_CHAR_HEIGHT),
				0.0f,
				color,
				*index
			}
		);
		rows[row].rightCursor -= DEBUG_CHAR_OFFSET;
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
			if (*sprite != instances[i]) {
				*sprite = instances[i];
			}
		}
		else {
			glyphIDs.push_back(
				renderer.addSprite(sheetIndex, 0, instances[i])
			);
		}
	}
	while (glyphIDs.size() > instances.size()) {
		renderer.removeSprite(glyphIDs.back());
		glyphIDs.pop_back();
	}

	recreateRows();

	//std::cout
	//	<< "Overlay instances: " << instances.size()
	//	<< ", tracked glyph IDs: " << glyphIDs.size()
	//	<< ", font sheet sprites: "
	//	<< renderer.getBatch(font->getSpriteSheetIndex())->size()
	//	<< '\n';

	instances.clear();
}

void DebugOverlay::clear() {
	for (auto glyph : glyphIDs) {
		renderer.removeSprite(glyph);
	}
	glyphIDs.clear();
}

uint32_t DebugOverlay::getSheetIndex() const {
	return font->getSpriteSheetIndex();
}
