#include <gtest/gtest.h>

#include <vector>

#include "types/SpriteUV.h"
#include <cstdint>
#include <array>

namespace TypeTests {
	TEST(SpriteUVTest, Generate2x2) {
		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.02f, 0.02f },{ 0.48f, 0.48f } },
			{ { 0.52f, 0.02f },{ 0.98f, 0.48f } },
			{ { 0.02f, 0.52f },{ 0.48f, 0.98f } },
			{ { 0.52f, 0.52f },{ 0.98f, 0.98f } }
		};

		EXPECT_EQ(
			generateGridUVs(
				100,
				100,
				46,
				46,
				2,
				0
			),
			atlasSprites
		);
	}

	TEST(SpriteUVTest, GenerateSampleFont) {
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

		EXPECT_EQ(
			generateGridUVs(
				444,
				274,
				32,
				32,
				2,
				1
			),
			atlasSprites
		);
	}
};