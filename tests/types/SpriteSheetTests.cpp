// SpriteSheetTests.cpp
#include <gtest/gtest.h>

#include <types/SpriteSheet.h>

#include <memory>
#include <cstdint>
#include <optional>
#include <vector>
#include <GLFW/glfw3.h>
#include <glm/fwd.hpp>
#include <types/SpriteInstance.h>
#include <types/SpriteUV.h>
#include <Vulkan/VkContext.h>

namespace TypeTests {

	class SpriteSheetTest : public ::testing::Test {
	protected:
		std::unique_ptr<SpriteSheet> sheet;

		GLFWwindow* window;
		VkContext ctxt;
		uint32_t ic1 = -1;
		
		const char* PATH = "assets/sprites/test.png";

        const std::vector<SpriteUV> atlasSprites = {
            { { 0.025f, 0.025f },{ 0.475f, 0.475f } },
            { { 0.525f, 0.025f },{ 0.975f, 0.475f } },
            { { 0.025f, 0.525f },{ 0.475f, 0.975f } },
            { { 0.525f, 0.525f },{ 0.975f, 0.975f } }
        };

		void SetUp() override {
			ASSERT_TRUE(glfwInit());

			glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
			glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

			window = glfwCreateWindow(
				800,
				600,
				"SpriteRenderer Tests",
				nullptr,
				nullptr
			);

			ASSERT_NE(window, nullptr);

			// Vulkan initialization
			ctxt.initialize(window);

			sheet = std::make_unique<SpriteSheet>(
				ctxt,
				PATH,
				atlasSprites
			);

            ic1 = sheet->addInstanceCollection();
		}

		void TearDown() override {
			sheet.reset();
		}

	};

	TEST_F(SpriteSheetTest, initialize) {
		EXPECT_NE(sheet, nullptr);
		EXPECT_NE(&sheet->getTexture(), nullptr);
		EXPECT_NE(&sheet->getAtlasBuffer(), nullptr);

		EXPECT_EQ(sheet->getSpriteCount(), 4);
		EXPECT_EQ(sheet->getMaxInstances(), 256);
		EXPECT_EQ(sheet->getAtlasBufferSize(), 64);
	}

	TEST_F(SpriteSheetTest, addsMultipleSprites) {
		constexpr uint32_t spriteCount = 100;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};


			uint32_t id = sheet->addSprite(ic1, instance);

			EXPECT_EQ(id, i);
			auto location = sheet->getSpriteLocation(ic1, id);
			ASSERT_TRUE(location.has_value());
			EXPECT_EQ(location.value(), i);
		}

		// Verify all sprites were added.
		EXPECT_EQ(sheet->getInstanceCount(ic1), spriteCount);
	}

	TEST_F(SpriteSheetTest, removeSprite) {
		constexpr uint32_t spriteCount = 100;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};

			uint32_t id = sheet->addSprite(ic1, instance);

		}

		EXPECT_EQ(sheet->getInstanceCount(ic1), 100);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 99), 99);

		auto& instance = sheet->getSprite(ic1, 99);

		EXPECT_TRUE(sheet->removeSprite(ic1, 0));
		EXPECT_EQ(sheet->getInstanceCount(ic1), 99);

		EXPECT_EQ(sheet->getSpriteLocation(ic1, 0), std::nullopt);

		EXPECT_EQ(sheet->getSpriteLocation(ic1, 99), 0);

		EXPECT_EQ(sheet->getSprite(ic1, 99), instance);
	}

	TEST_F(SpriteSheetTest, removeMultipleSprites) {
		constexpr uint32_t spriteCount = 100;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};

			uint32_t id = sheet->addSprite(ic1, instance);
		}

		EXPECT_EQ(sheet->getInstanceCount(ic1), spriteCount);

		EXPECT_TRUE(sheet->removeSprite(ic1, 99));

		EXPECT_TRUE(sheet->removeSprite(ic1, 67));

		EXPECT_TRUE(sheet->removeSprite(ic1, 25));

		EXPECT_EQ(sheet->getInstanceCount(ic1), spriteCount - 3);

		EXPECT_EQ(sheet->getSpriteLocation(ic1, 99), std::nullopt);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 67), std::nullopt);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 25), std::nullopt);
	}

	TEST_F(SpriteSheetTest, deleteInvalidID) {
		EXPECT_EQ(sheet->getInstanceCount(ic1), 0);
		for (int i = 0; i < sheet->getMaxInstances(); ++i) {
			EXPECT_EQ(sheet->removeSprite(ic1, i), false);
		}
		EXPECT_EQ(sheet->removeSprite(ic1, UINT32_MAX), false);

		constexpr uint32_t spriteCount = 5;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(static_cast<float>(i), 0.0f, 0.0f),
				.scale = glm::vec2(1.0f),
				.rotation = 0.0f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};

			sheet->addSprite(ic1, instance);
		}

		EXPECT_EQ(sheet->removeSprite(ic1, UINT32_MAX), false);
	}

	TEST_F(SpriteSheetTest, findInvalidID) {
		EXPECT_EQ(sheet->getInstanceCount(ic1), 0);

		for (int i = 0; i < sheet->getMaxInstances(); ++i) {
			EXPECT_EQ(sheet->getSpriteLocation(ic1, i), std::nullopt);
		}
		EXPECT_EQ(sheet->getSpriteLocation(ic1, UINT32_MAX), std::nullopt);
	}

	TEST_F(SpriteSheetTest, removeMiddleSprite) {
		constexpr uint32_t spriteCount = 5;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(static_cast<float>(i), 0.0f, 0.0f),
				.scale = glm::vec2(1.0f),
				.rotation = 0.0f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};

			sheet->addSprite(ic1, instance);
		}

		EXPECT_TRUE(sheet->removeSprite(ic1, 1));

		EXPECT_EQ(sheet->getInstanceCount(ic1), 4);

		EXPECT_EQ(sheet->getSpriteLocation(ic1, 0), 0);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 1), std::nullopt);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 2), 2);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 3), 3);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 4), 1);
	}

	TEST_F(SpriteSheetTest, removeOnlySprite) {
		SpriteInstance instance{
			.position = { 0.0f, 0.0f , 0.0f},
			.scale = { 1.0f, 1.0f },
			.rotation = 0.0f,
			.tint = glm::vec4(1.0f),
			.spriteIndex = 0
		};
		sheet->addSprite(
			ic1,
			instance
		);

		EXPECT_TRUE(sheet->removeSprite(ic1, 0));

		EXPECT_EQ(sheet->getInstanceCount(ic1), 0);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, 0), std::nullopt);
	}

	TEST_F(SpriteSheetTest, addsSpriteAfterDeletion) {
		// Test creates ids:
		// 0, 1, 2 -> locations: 0, 1, 2
		// Remove id 2. => location 2 is now open
		// new added sprite should have location 2
		constexpr uint32_t spriteCount = 3;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(static_cast<float>(i), 0.0f, 0.0f),
				.scale = glm::vec2(1.0f),
				.rotation = 0.0f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};

			sheet->addSprite(ic1, instance);
		}

		EXPECT_TRUE(sheet->removeSprite(ic1, 1));
		EXPECT_EQ(sheet->getInstanceCount(ic1), 2);

		SpriteInstance instance{
			.position = glm::vec3(10.0f, 10.0f, 0.0f),
			.scale = glm::vec2(1.0f),
			.rotation = 0.0f,
			.tint = glm::vec4(1.0f),
			.spriteIndex = 0
		};

		uint32_t id = sheet->addSprite(ic1, instance);

		EXPECT_EQ(id, 3);
		EXPECT_EQ(sheet->getInstanceCount(ic1), 3);
		EXPECT_EQ(sheet->getSpriteLocation(ic1, id), 2);
	}

	TEST_F(SpriteSheetTest, multipleInstancesCollection) {
		sheet.reset();

		sheet = std::make_unique<SpriteSheet>(
			ctxt,
			PATH,
			atlasSprites,
			1000
		);

		EXPECT_EQ(sheet->getInstanceCollectionSize(), 0);

		uint32_t mi1 = sheet->addInstanceCollection();
		EXPECT_EQ(sheet->getInstanceCollectionSize(), 1);

		uint32_t mi2 = sheet->addInstanceCollection();
		EXPECT_EQ(sheet->getInstanceCollectionSize(), 2);

		uint32_t mi1Add = 50;
		uint32_t mi2Add = 45;
		for (uint32_t i = 0; i < mi1Add; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};


			uint32_t id = sheet->addSprite(mi1, instance);

			EXPECT_EQ(id, i);
			auto location = sheet->getSpriteLocation(mi1, id);
			ASSERT_TRUE(location.has_value());
			EXPECT_EQ(location.value(), i);
		}

		for (uint32_t i = 0; i < mi2Add; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};


			uint32_t id = sheet->addSprite(mi2, instance);

			// Not equal since ids are expected to not be reused,
			// 
			EXPECT_NE(id, i);
			auto location = sheet->getSpriteLocation(mi2, id);
			ASSERT_TRUE(location.has_value());
			EXPECT_EQ(location.value(), i);
		}

		EXPECT_EQ(sheet->getInstanceCount(mi1), mi1Add);
		EXPECT_EQ(sheet->getInstanceCount(mi2), mi2Add);
	}

	TEST_F(SpriteSheetTest, getSprites) {
		constexpr uint32_t spriteCount = 100;

		for (uint32_t i = 0; i < spriteCount; ++i) {
			SpriteInstance instance{
				.position = glm::vec3(
					static_cast<float>(i),
					static_cast<float>(i + 1),
					0.0f
				),
				.scale = glm::vec2(1.0f, 1.0f),
				.rotation = static_cast<float>(i) * 0.1f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = i % 4
			};


			uint32_t id = sheet->addSprite(ic1, instance);

			EXPECT_EQ(id, i);
			auto location = sheet->getSpriteLocation(ic1, id);
			ASSERT_TRUE(location.has_value());
			EXPECT_EQ(location.value(), i);
		}

		auto *sprites = sheet->getSprites(ic1);
		glm::vec3 expectedPos = { 1.0,1.0, 1.0 };
		sprites->instances[0].position = expectedPos;
		EXPECT_EQ(sprites->instances[0].position, expectedPos);
	}

	TEST_F(SpriteSheetTest, getRenderSpaceDefaultsToWorld) {
		EXPECT_EQ(sheet->getRenderSpace(ic1), RenderSpace::World);
	}

	TEST_F(SpriteSheetTest, addInstanceCollectionWithRenderSpace) {
		uint32_t screenCollection = sheet->addInstanceCollection(RenderSpace::Screen);
		uint32_t worldCollection = sheet->addInstanceCollection(RenderSpace::World);

		EXPECT_EQ(sheet->getRenderSpace(screenCollection), RenderSpace::Screen);
		EXPECT_EQ(sheet->getRenderSpace(worldCollection), RenderSpace::World);
		EXPECT_EQ(sheet->getInstanceCount(screenCollection), 0);
		EXPECT_EQ(sheet->getInstanceCount(worldCollection), 0);
	}

	TEST_F(SpriteSheetTest, getSpriteThrowsForInvalidId) {
		EXPECT_THROW(sheet->getSprite(ic1, 0), std::out_of_range);
		EXPECT_THROW(sheet->getSprite(ic1, UINT32_MAX), std::out_of_range);

		SpriteInstance instance{
			.position = { 1.0f, 2.0f, 3.0f },
			.scale = { 1.0f, 1.0f },
			.rotation = 0.0f,
			.tint = glm::vec4(1.0f),
			.spriteIndex = 0
		};
		uint32_t id = sheet->addSprite(ic1, instance);

		EXPECT_NO_THROW(sheet->getSprite(ic1, id));
		EXPECT_EQ(sheet->getSprite(ic1, id).position, instance.position);

		const SpriteSheet& constSheet = *sheet;
		EXPECT_NO_THROW(constSheet.getSprite(ic1, id));
		EXPECT_EQ(constSheet.getSprite(ic1, id).spriteIndex, 0u);
		EXPECT_THROW(constSheet.getSprite(ic1, UINT32_MAX), std::out_of_range);
	}

	TEST_F(SpriteSheetTest, addSpriteThrowsWhenSpriteIndexOutOfRange) {
		SpriteInstance instance{
			.position = { 0.0f, 0.0f, 0.0f },
			.scale = { 1.0f, 1.0f },
			.rotation = 0.0f,
			.tint = glm::vec4(1.0f),
			.spriteIndex = sheet->getSpriteCount()
		};

		EXPECT_THROW(sheet->addSprite(ic1, instance), std::out_of_range);
		EXPECT_EQ(sheet->getInstanceCount(ic1), 0);
	}

	TEST_F(SpriteSheetTest, addSpriteThrowsWhenCapacityExceeded) {
		sheet.reset();
		sheet = std::make_unique<SpriteSheet>(
			ctxt,
			PATH,
			atlasSprites,
			2
		);
		EXPECT_EQ(sheet->getMaxInstances(), 2u);
		uint32_t collection = sheet->addInstanceCollection();

		auto makeInstance = [](uint32_t index) {
			return SpriteInstance{
				.position = glm::vec3(static_cast<float>(index), 0.0f, 0.0f),
				.scale = glm::vec2(1.0f),
				.rotation = 0.0f,
				.tint = glm::vec4(1.0f),
				.spriteIndex = 0
			};
		};

		EXPECT_NO_THROW(sheet->addSprite(collection, makeInstance(0)));
		EXPECT_NO_THROW(sheet->addSprite(collection, makeInstance(1)));
		EXPECT_THROW(sheet->addSprite(collection, makeInstance(2)), std::length_error);
		EXPECT_EQ(sheet->getInstanceCount(collection), 2);
	}

	TEST_F(SpriteSheetTest, singleSpriteAtlasAndCustomMaxInstances) {
		sheet.reset();
		const std::vector<SpriteUV> singleSprite = {
			{ { 0.0f, 0.0f }, { 1.0f, 1.0f } }
		};
		sheet = std::make_unique<SpriteSheet>(
			ctxt,
			PATH,
			singleSprite,
			42
		);

		EXPECT_EQ(sheet->getSpriteCount(), 1);
		EXPECT_EQ(sheet->getAtlasBufferSize(), sizeof(SpriteUV));
		EXPECT_EQ(sheet->getMaxInstances(), 42u);
		EXPECT_EQ(sheet->getInstanceCollectionSize(), 0);
	}

	TEST_F(SpriteSheetTest, constructorThrowsWhenSpritesEmpty) {
		const std::vector<SpriteUV> emptySprites;
		EXPECT_THROW(
			(SpriteSheet(ctxt, PATH, emptySprites)),
			std::invalid_argument
		);
	}
}