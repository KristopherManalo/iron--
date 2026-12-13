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

	void print(
		const std::string& text,
		glm::vec2 position
	);

	void draw();

	uint32_t getSheetIndex() const;
private:
	VkContext& ctxt;
	SpriteRenderer& renderer;
	std::unique_ptr<BitmapFont> font;

	std::vector<SpriteID> glyphIDs;
	std::vector<SpriteInstance> instances;
};