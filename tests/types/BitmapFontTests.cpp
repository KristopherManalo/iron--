#include <gtest/gtest.h>

#include <memory>
#include "types/BitmapFont.h"
#include "types/SpriteUV.h"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace TypeTests {
	static std::vector<SpriteUV> generateAtlasVector() {
		std::vector<SpriteUV> atlasSprites;
		
		const std::array<uint32_t, 12> xPositions = {
			3, 39, 75, 111, 147, 183,
			219, 255, 291, 327, 363, 399
		};

		const std::array<uint32_t, 7> yPositions = {
			3, 39, 75, 111, 147, 183, 219
		};

		for (uint32_t y : yPositions) {
			for (uint32_t x : xPositions) {
				atlasSprites.push_back({
					{
						static_cast<float>(x) / 444.0f,
						static_cast<float>(y) / 274.0f
					},
					{
						static_cast<float>(x + 32) / 444.0f,
						static_cast<float>(y + 32) / 274.0f
					}
					});
			}
		}

		return atlasSprites;
	}

	constexpr char raw[] =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"abcdefghijklmnopqrstuvwxyz"
		"0123456789\0\0\0"
		"!@#$%^&*()\0\0\0"
		",./<>?;':\"\0\0\0"
		"[]\\{}|-=_+`~\0";

	std::string alphabet(raw, sizeof(raw) - 1);

	TEST(BitmapFontTests, initWithUVs) {
		std::unique_ptr<BitmapFont> font;
		font = make_unique<BitmapFont>(
			alphabet,
			0,
			generateGridUVs(
				444,
				274,
				32,
				32,
				2,
				1
			)
		);

		EXPECT_EQ(
			font->getSpriteSheetIndex(),
			0
		);

		auto expected = generateAtlasVector();
		auto& actual = font->getUVs();

		EXPECT_EQ(
			expected,
			actual
		);

		for (uint32_t i = 0; i < alphabet.size(); ++i) {
			char tmp = alphabet[i];
			if (tmp == '\0') continue;
			EXPECT_EQ(
				font->getGlyphIndex(tmp),
				i
			);
		}
	}

	TEST(BitmapFontTests, initWithSheetInfo) {
		std::unique_ptr<BitmapFont> font;
		font = std::make_unique<BitmapFont>(
			alphabet,
			0,
			444,
			274,
			32,
			32,
			2,
			1
		);

		EXPECT_EQ(
			font->getSpriteSheetIndex(),
			0
		);

		auto expected = generateAtlasVector();
		auto& actual = font->getUVs();

		EXPECT_EQ(
			expected,
			actual
		);

		for (uint32_t i = 0; i < alphabet.size(); ++i) {
			char tmp = alphabet[i];
			if (tmp == '\0') continue;
			EXPECT_EQ(
				font->getGlyphIndex(tmp),
				i
			);
		}
	}
};