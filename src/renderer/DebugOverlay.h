#pragma once
#include <string>
#include <glm/glm.hpp>
#include <glm/fwd.hpp>
#include "SpriteRenderer.h"
#include <types/BitmapFont.h>
#include <vector>
#include <types/SpriteUV.h>
#include <Vulkan/VkContext.h>
#include <memory>
#include <types/SpriteInstance.h>
#include <cstdint>
#include <array>
#include <vulkan/vulkan_core.h>

static constexpr float DEBUG_CHAR_WIDTH = 32.0f;
static constexpr float DEBUG_CHAR_HEIGHT = 32.0f;

static constexpr float DEBUG_SPACE_OFFSET = DEBUG_CHAR_WIDTH / 2 + 2.0f;
static constexpr float DEBUG_CHAR_OFFSET = DEBUG_CHAR_WIDTH / 2 + 2.0f;

static constexpr float DEBUG_LINE_PADDING = 5.0f;

static constexpr int ROW_NUMBERS = 20;

static constexpr glm::vec4 DEFAULT_COLOR =
	{ 0.0f, 0.0f, 0.0f, 1.0f };

struct DebugRow {
	float leftCursor;
	float rightCursor;
	float yPosition;
};

class DebugOverlay {
public:
	DebugOverlay(
		VkContext& ctxt,
		SpriteRenderer& renderer
	);

	~DebugOverlay();

	void loadFont(
		std::string& path,
		std::vector<SpriteUV> sprites,
		std::string& characters
	);

	void cleanup();

	void recreateRows();

	void resize(VkExtent2D extent);

	void print(
		const std::string& text,
		glm::vec2 position,
		glm::vec4 color = DEFAULT_COLOR
	);

	void printLeft(
		const std::string& text,
		int row,
		glm::vec4 color = DEFAULT_COLOR
	);

	void printRight(
		const std::string& text,
		int row,
		glm::vec4 color = DEFAULT_COLOR
	);

	void draw();

	void clear();

	uint32_t getSheetIndex() const;
private:
	VkContext& ctxt;
	SpriteRenderer& renderer;
	std::unique_ptr<BitmapFont> font;

	VkExtent2D extent{1280, 720};

	std::vector<SpriteID> glyphIDs;
	std::vector<SpriteInstance> instances;

	uint32_t overlayInstanceIndex;

	float leftMargin = 20.0f;
	float rightMargin = 20.0f;
	float rowHeight = DEBUG_CHAR_WIDTH + DEBUG_LINE_PADDING;

	//std::array<float, ROW_NUMBERS> rows;
	std::vector<DebugRow> rows;
};