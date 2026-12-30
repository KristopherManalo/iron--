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
#include <algorithm>
#include <format>
#include <stdexcept>
#include <vulkan/vulkan_core.h>

namespace {
	// Every glyph uses the same size/rotation.
	constexpr glm::vec2 GLYPH_SIZE{DEBUG_CHAR_WIDTH, DEBUG_CHAR_HEIGHT};
}

DebugOverlay::DebugOverlay(
	VkContext& ctxt,
	SpriteRenderer& renderer
) : ctxt(ctxt),
	renderer(renderer) {
	glyphIndexByChar.fill(-1);
	recreateRows();
}

DebugOverlay::~DebugOverlay() {
	cleanup();
}

void DebugOverlay::loadFont(
	std::string& path,
	std::vector<SpriteUV> sprites,
	std::string& characters
) {
	// Remove sprites staged against a previous font sheet, if any.
	if (!glyphIDs.empty()) {
		clear();
	}

	sheetIndex = renderer.loadSpriteSheet(
		path,
		sprites,
		100000
	);

	font = std::make_unique<BitmapFont>(
		characters,
		sheetIndex,
		sprites
	);

	// Build the direct lookup once; print*() then never hash.
	glyphIndexByChar.fill(-1);
	for (size_t i = 0; i < characters.size(); ++i) {
		if (characters[i] == '\0') {
			continue;
		}
		// Last duplicate wins, matching BitmapFont::characterMap.
		glyphIndexByChar[static_cast<unsigned char>(characters[i])]
			= static_cast<int32_t>(i);
	}

	auto collection = renderer.addInstanceCollection(
		sheetIndex,
		RenderSpace::Screen
	);
	if (collection.has_value()) {
		overlayInstanceIndex = *collection;
	}
}

void DebugOverlay::cleanup() {
	font.reset();
	glyphIndexByChar.fill(-1);
}

void DebugOverlay::initRows() {
	for (size_t i = 0; i < rows.size(); ++i) {
		rows[i] = DebugRow{
			.leftCursor = leftMargin,
			.rightCursor = static_cast<float>(extent.width) - rightMargin,
			.yPosition = static_cast<float>(i) * rowHeight + DEBUG_CHAR_HEIGHT
		};
	}
}

void DebugOverlay::resetRowCursors() {
	for (auto& row : rows) {
		row.leftCursor = leftMargin;
		row.rightCursor = static_cast<float>(extent.width) - rightMargin;
	}
}

void DebugOverlay::recreateRows() {
	initRows();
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
	if (!font) {
		return;
	}
	instances.reserve(instances.size() + text.size());
	glm::vec2 cursor = position;
	for (char c : text) {
		if (c == ' ') {
			cursor.x += DEBUG_SPACE_OFFSET;
			continue;
		}

		int32_t index = glyphIndexByChar[static_cast<unsigned char>(c)];
		if (index < 0) {
#ifndef NDEBUG
			std::cerr << "DebugOverlay: could not find '" << c << "'\n";
#endif
			continue;
		}

		instances.push_back(
			SpriteInstance{
				glm::vec3{cursor.x, cursor.y, 0.0f},
				GLYPH_SIZE,
				0.0f,
				color,
				static_cast<uint32_t>(index)
			}
		);
		cursor.x += DEBUG_CHAR_OFFSET;
	}
}

void DebugOverlay::printLeft(
	const std::string& text,
	int row,
	glm::vec4 color
) {
	if (!font || row < 0 || row >= ROW_NUMBERS) {
		return;
	}
	instances.reserve(instances.size() + text.size());
	DebugRow& rowRef = rows[row];
	float cursor = rowRef.leftCursor;
	float y = rowRef.yPosition;
	for (char c : text) {
		if (c == ' ') {
			cursor += DEBUG_SPACE_OFFSET;
			continue;
		}
		int32_t index = glyphIndexByChar[static_cast<unsigned char>(c)];
		if (index < 0) {
#ifndef NDEBUG
			std::cerr << "DebugOverlay: could not find '" << c << "'\n";
#endif
			continue;
		}
		instances.push_back(
			SpriteInstance{
				glm::vec3{cursor, y, 0.0f},
				GLYPH_SIZE,
				0.0f,
				color,
				static_cast<uint32_t>(index)
			}
		);
		cursor += DEBUG_CHAR_OFFSET;
	}
	rowRef.leftCursor = cursor;
}

void DebugOverlay::printRight(
	const std::string& text,
	int row,
	glm::vec4 color
) {
	if (!font || row < 0 || row >= ROW_NUMBERS) {
		return;
	}
	instances.reserve(instances.size() + text.size());
	DebugRow& rowRef = rows[row];
	float cursor = rowRef.rightCursor;
	float y = rowRef.yPosition;
	for (int i = static_cast<int>(text.size()) - 1; i >= 0; --i) {
		char c = text[i];
		if (c == ' ') {
			cursor -= DEBUG_SPACE_OFFSET;
			continue;
		}
		int32_t index = glyphIndexByChar[static_cast<unsigned char>(c)];
		if (index < 0) {
#ifndef NDEBUG
			std::cerr << "DebugOverlay: could not find '" << c << "'\n";
#endif
			continue;
		}
		instances.push_back(
			SpriteInstance{
				glm::vec3{cursor, y, 0.0f},
				GLYPH_SIZE,
				0.0f,
				color,
				static_cast<uint32_t>(index)
			}
		);
		cursor -= DEBUG_CHAR_OFFSET;
	}
	rowRef.rightCursor = cursor;
}

void DebugOverlay::draw() {
	if (!font) {
		instances.clear();
		return;
	}

	const size_t common = std::min(instances.size(), glyphIDs.size());
	for (size_t i = 0; i < common; ++i) {
		// Unchanged glyph: skip the renderer lookup entirely.
		// (getSprite() marks the batch dirty even for unchanged
		// glyphs, forcing a full instance-buffer re-upload.)
		if (submitted[i] == instances[i]) {
			continue;
		}
		SpriteInstance* sprite = renderer.getSprite(glyphIDs[i]);
		if (!sprite) {
			throw std::runtime_error(
				"DebugOverlay: failed to retrieve sprite"
			);
		}
		*sprite = instances[i];
		submitted[i] = instances[i];
	}

	for (size_t i = common; i < instances.size(); ++i) {
		glyphIDs.push_back(
			renderer.addSprite(sheetIndex, overlayInstanceIndex, instances[i])
		);
		submitted.push_back(instances[i]);
	}

	while (glyphIDs.size() > instances.size()) {
		renderer.removeSprite(glyphIDs.back());
		glyphIDs.pop_back();
		submitted.pop_back();
	}

	resetRowCursors();
	instances.clear();
}

void DebugOverlay::clear() {
	for (auto glyph : glyphIDs) {
		renderer.removeSprite(glyph);
	}
	glyphIDs.clear();
	submitted.clear();
	instances.clear();
}

uint32_t DebugOverlay::getSheetIndex() const {
	return sheetIndex;
}
