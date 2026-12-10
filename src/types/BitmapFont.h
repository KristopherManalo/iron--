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

/// @brief Contains metadata about a font sprite sheet.
///
/// Requires spritesheet already being registered
/// by sprite renderer.
class BitmapFont {
public:
	/// @brief Create metadata with SpriteUV Vector
	/// @param characters String representing order,
	/// null-terminating \0 representing empty spaces.
	/// @param sheetIndex Index of sprite sheet.
	/// @param sprites Vector of SpriteUV info
	BitmapFont(
		const std::string& characters,
		uint32_t sheetIndex,
		const std::vector<SpriteUV>& sprites
	);

	/// @brief Creates metadata using information
	/// about SpriteSheet.
	/// @param characters String representign order,
	/// null-terminating \0 representing empty spaces.
	/// @param sheetIndex Index of sprite sheet.
	/// @param textureWidth Sprite sheet width.
	/// @param textureHeight Sprite sheet height.
	/// @param spriteWidth Sprite width.
	/// @param spriteHeight Sprite height.
	/// @param padding Padding per sprite.
	/// @param margin Margin between sprites
	/// and end of image.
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

	/// @brief Gets UV index into sprite sheet of glyph
	/// @param c Char to find.
	/// @return std::nulopt if not find, 
	/// otherwise uint32_t.
	std::optional<uint32_t> getGlyphIndex(char c) const;

	/// @brief Gets sprite sheet index.
	/// @return Index of sprite sheet.
	uint32_t getSpriteSheetIndex() const;

	/// @brief Gets SpriteUV vector of font.
	/// @return Vector of SpriteUVs.
	const std::vector<SpriteUV>& getUVs() const;
private:
	std::unordered_map<char, uint32_t> characterMap;

	float characterSpacing = 0.0f;
	float lineSpacing = 0.0f;

	std::optional<uint32_t> spriteSheetIndex;

	std::vector<SpriteUV> sprites;
};