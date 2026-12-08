#pragma once
#include <Vulkan/VkContext.h>
#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

#include "types/SpriteSheet.h"
#include "types/SpriteUV.h"
#include <glm/fwd.hpp>
#include <optional>

struct Glyph {
	SpriteUV uv;
	glm::vec2 size;
	float advance;
};

/// @brief Contains metadata about a font sprite sheet
class BitmapFont {
public:
	/// @brief 
	/// @param characters 
	/// @param sheetIndex 
	/// @param sprites 
	BitmapFont(
		const std::string& characters,
		uint32_t sheetIndex,
		const std::vector<SpriteUV>& sprites
	);

	/// @brief 
	/// @param characters 
	/// @param sheetIndex 
	/// @param textureWidth 
	/// @param textureHeight 
	/// @param spriteWidth 
	/// @param spriteHeight 
	/// @param padding 
	/// @param margin 
	BitmapFont(
		const std::string& characters,
		uint32_t sheetIndex,
		uint32_t textureWidth,
		uint32_t textureHeight,
		uint32_t spriteWidth,
		uint32_t spriteHeight,
		uint32_t padding = 2,
		uint32_t margin = 0
	);

	BitmapFont(const BitmapFont&) = delete;

	~BitmapFont();

    bool operator==(const BitmapFont&) const = default;

	void cleanup();

	/// @brief 
	/// @param c 
	/// @return 
	std::optional<uint32_t> getGlyphIndex(char c) const;

	uint32_t getSpriteSheetIndex() const;

	const std::vector<SpriteUV>& getUVs() const;
private:
	//std::unique_ptr<SpriteSheet> fontSheet;
	std::unordered_map<char, uint32_t> characterMap;

	float characterSpacing = 0.0f;
	float lineSpacing = 0.0f;

	std::optional<uint32_t> spriteSheetIndex;

	std::vector<SpriteUV> sprites;
};