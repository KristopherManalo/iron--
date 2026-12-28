// SpriteRendererTests.cpp
#include <gtest/gtest.h>

#include <memory>

#include "renderer/SpriteRenderer.h"
#include "renderer/RenderPassManager.h"
#include "Vulkan/VkContext.h"
#include "resources/Buffer.h"
#include "types/CameraUBO.h"
#include <array>
#include <cstdint>
#include <vector>
#include <GLFW/glfw3.h>
#include <glm/fwd.hpp>
#include <types/SpriteInstance.h>
#include <types/SpriteSheet.h>
#include <vulkan/vulkan_core.h>
#include <types/SpriteUV.h>
#include <glm/gtc/matrix_transform.hpp>
#include <optional>


namespace RendererTests {
	class SpriteRendererTest : public ::testing::Test {
	protected:
		GLFWwindow* window = nullptr;

		VkContext ctxt;
		RenderPassManager renderPassManager;

		std::unique_ptr<SpriteRenderer> spriteRenderer;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> uniformBuffers;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> uniformBuffers2;

		uint32_t tempSheet = -1;

		uint32_t ic1 = -1; 

		void SetUp() override {
			// GLFW initialization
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

			// Render pass initialization
			renderPassManager.initialize(
				ctxt.getDevice(),
				ctxt.getSwapChainImageFormat()
			);

			renderPassManager.getMainRenderPass();

			// Uniform buffers
			createUniformBuffers();
			createUniformBuffers2();

			// Sprite renderer initialization
			spriteRenderer = std::make_unique<SpriteRenderer>(
				ctxt,
				renderPassManager
			);

			// Test sprite sheet
			const std::vector<SpriteUV> atlasSprites = {
				{ { 0.025f, 0.025f },{ 0.475f, 0.475f } },
				{ { 0.525f, 0.025f },{ 0.975f, 0.475f } },
				{ { 0.025f, 0.525f },{ 0.475f, 0.975f } },
				{ { 0.525f, 0.525f },{ 0.975f, 0.975f } }
			};

			tempSheet = spriteRenderer->loadSpriteSheet(
				"assets/sprites/test.png",
				atlasSprites
				//RenderSpace::World
			);

			spriteRenderer->initialize(
				uniformBuffers,
				uniformBuffers2
			);

            ic1 = *(spriteRenderer->addInstanceCollection(tempSheet));
		}

		void TearDown() override {
			if (spriteRenderer) {
				spriteRenderer->cleanup();
				spriteRenderer.reset();
			}

			// Release uniform buffers
			for (auto& buffer : uniformBuffers) {
				buffer.reset();
			}
			for (auto& buffer : uniformBuffers2) {
				buffer.reset();
			}

			// Clean up remaining Vulkan resources
			renderPassManager.cleanup();
			ctxt.cleanup();

			if (window) {
				glfwDestroyWindow(window);
				window = nullptr;
			}

			glfwTerminate();
		}

		void createUniformBuffers() {
			for (size_t i = 0; i < VkContext::MAX_FRAMES_IN_FLIGHT; i++) {
				uniformBuffers[i] = std::make_unique<Buffer>(
					ctxt,
					sizeof(CameraUBO),
					VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
					| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				);
			};
		}

		void createUniformBuffers2() {
			for (size_t i = 0; i < VkContext::MAX_FRAMES_IN_FLIGHT; i++) {
				uniformBuffers2[i] = std::make_unique<Buffer>(
					ctxt,
					sizeof(CameraUBO),
					VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
					| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				);
				CameraUBO ubo{
					.view = glm::mat4(1.0f),
					.projection = glm::ortho(
						0.0f,
						static_cast<float>(ctxt.getSwapChainExtent().width),
						static_cast<float>(ctxt.getSwapChainExtent().height),
						0.0f,
						-1.0f,
						1.0f
					)
				};
				uniformBuffers2[i]->write(&ubo, sizeof(ubo), 0);
			};
		}

		SpriteInstance makeSprite(
			glm::vec3 position = { 0.0f, 0.0f, 0.0f },
			glm::vec2 scale = { 1.0f, 1.0f },
			float rotation = 0.0f,
			glm::vec4 tint = { 1.0f, 1.0f, 1.0f, 1.0f },
			uint32_t spriteIndex = 0
		) {
			return { position, scale, rotation, tint, spriteIndex };
		}
	};

	TEST_F(SpriteRendererTest, initializesSuccessfully) {
		EXPECT_NE(spriteRenderer, nullptr);
	}

	TEST_F(SpriteRendererTest, addSprites) {
		constexpr uint32_t columns = 10;
		constexpr uint32_t rows = 10;
		constexpr float spacing = 0.5f;

		const std::vector<glm::vec4> tints = {
			{ 1.0f, 0.5f, 0.5f, 1.0f }, // Pink
			{ 0.5f, 1.0f, 0.5f, 1.0f }, // Green
			{ 0.5f, 0.5f, 1.0f, 1.0f }, // Blue
			{ 1.0f, 1.0f, 0.5f, 1.0f }, // Yellow
			{ 1.0f, 0.5f, 1.0f, 1.0f }, // Purple
			{ 0.5f, 1.0f, 1.0f, 1.0f }, // Cyan
		};

		//instances.reserve(columns * rows);
		std::vector<SpriteInstance> expectedInstances;
		for (uint32_t y = 0; y < rows; ++y) {
			for (uint32_t x = 0; x < columns; ++x) {
				uint32_t index = y * columns + x;

				glm::vec4 tint = index < 4
					? glm::vec4(1.0f)
					: tints[(static_cast<unsigned long long>(index) - 4) % tints.size()];

				SpriteInstance instance = {
						{ 4.0f + x * spacing, 1.0f + y * spacing, 0.5f },
						{ 0.5f, 0.5f },
						0.0f,
						tint,
						index % 4
				};

				expectedInstances.push_back(instance);

				auto sprite = spriteRenderer->addSprite(
					tempSheet,
					ic1,
					instance
				);
				EXPECT_EQ(sprite.sheetIndex, 0);
				EXPECT_EQ(sprite.instanceIndex, ic1);
				EXPECT_EQ(sprite.sheetID, index);
			}
		}

		auto batchCount = spriteRenderer->getBatchAmount(
			0, ic1
		);
		EXPECT_EQ(expectedInstances.size(), batchCount);
		auto batch = spriteRenderer->getBatch(
			0, ic1
		);

		ASSERT_NE(batch, nullptr);

		for (size_t j = 0; j < batchCount; ++j) {
			//EXPECT_EQ(expectedInstances[j], batch->at(j));
			EXPECT_EQ(expectedInstances[j], batch->instances[j]);
		}
	}

	//TEST_F(SpriteRendererTest, deleteSprites) {
	//	
	//}

	//TEST_F(SpriteRendererTest, addSecondSheet) {

	//}
	TEST_F(SpriteRendererTest, deleteSprites) {
		const std::vector<SpriteInstance> instances = {
			makeSprite({ 1.0f, 1.0f, 0.0f }),
			makeSprite({ 2.0f, 2.0f, 0.0f }),
			makeSprite({ 3.0f, 3.0f, 0.0f }),
			makeSprite({ 4.0f, 4.0f, 0.0f })
		};

		std::vector<SpriteID> ids;
		for (const auto& instance : instances) {
			ids.push_back(spriteRenderer->addSprite(tempSheet, ic1, instance));
		}

		// Delete a sprite in the middle.
		ASSERT_TRUE(spriteRenderer->removeSprite(ids[1]));

		auto batch = spriteRenderer->getBatch(tempSheet, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 3);

		EXPECT_EQ(batch->instances.at(0), instances[0]);
		EXPECT_EQ(batch->instances.at(1), instances[3]);
		EXPECT_EQ(batch->instances.at(2), instances[2]);

		// Deleting the same ID again should fail.
		EXPECT_FALSE(spriteRenderer->removeSprite(ids[1]));

		// The other IDs must remain valid after compaction.
		EXPECT_TRUE(spriteRenderer->removeSprite(ids[0]));
		EXPECT_TRUE(spriteRenderer->removeSprite(ids[3]));
		EXPECT_TRUE(spriteRenderer->removeSprite(ids[2]));

		ASSERT_TRUE(spriteRenderer->getBatchAmount(ic1, tempSheet).has_value());
		EXPECT_EQ(spriteRenderer->getBatchAmount(ic1, tempSheet).value(), 0);
	}

	TEST_F(SpriteRendererTest, deleteFirstSprite) {
		const auto first = makeSprite({ 1.0f, 0.0f, 0.0f });
		const auto second = makeSprite({ 2.0f, 0.0f, 0.0f });
		const auto third = makeSprite({ 3.0f, 0.0f, 0.0f });

		const auto firstID = spriteRenderer->addSprite(tempSheet, ic1, first);
		const auto secondID = spriteRenderer->addSprite(tempSheet, ic1, second);
		const auto thirdID = spriteRenderer->addSprite(tempSheet, ic1, third);

		ASSERT_TRUE(spriteRenderer->removeSprite(firstID));

		const auto batch = spriteRenderer->getBatch(tempSheet, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 2);

		EXPECT_EQ(batch->instances.at(0), third);
		EXPECT_EQ(batch->instances.at(1), second);

		EXPECT_TRUE(spriteRenderer->removeSprite(secondID));
		ASSERT_EQ(batch->instances.size(), 1);
		EXPECT_TRUE(spriteRenderer->removeSprite(thirdID));
		ASSERT_EQ(batch->instances.size(), 0);
	}

	TEST_F(SpriteRendererTest, deleteOnlySprite) {
		const auto instance = makeSprite();
		const auto id = spriteRenderer->addSprite(tempSheet, ic1, instance);

		ASSERT_TRUE(spriteRenderer->removeSprite(id));

		const auto batchAmount = spriteRenderer->getBatchAmount(tempSheet, ic1);
		ASSERT_TRUE(batchAmount.has_value());
		EXPECT_EQ(batchAmount.value(), 0);

		const auto batch = spriteRenderer->getBatch(tempSheet, ic1);
		ASSERT_NE(batch, nullptr);
		EXPECT_TRUE(batch->instances.empty());

		EXPECT_FALSE(spriteRenderer->removeSprite(id));
	}

	TEST_F(SpriteRendererTest, addAfterDeletionUsesNewID) {
		const auto first = spriteRenderer->addSprite(
			tempSheet, ic1, makeSprite({ 1.0f, 0.0f, 0.0f })
		);
		const auto second = spriteRenderer->addSprite(
			tempSheet, ic1, makeSprite({ 2.0f, 0.0f, 0.0f })
		);

		ASSERT_TRUE(spriteRenderer->removeSprite(first));

		const auto third = spriteRenderer->addSprite(
			tempSheet, ic1, makeSprite({ 3.0f, 0.0f, 0.0f })
		);

		EXPECT_EQ(third.sheetIndex, tempSheet);
		EXPECT_EQ(third.sheetID, 2);
		EXPECT_NE(third.sheetID, first.sheetID);
		EXPECT_NE(third.sheetID, second.sheetID);

		const auto batch = spriteRenderer->getBatch(tempSheet, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 2);

		EXPECT_EQ(batch->instances.at(0), second.sheetID == 1
			? makeSprite({ 2.0f, 0.0f, 0.0f })
			: SpriteInstance{});
		EXPECT_EQ(batch->instances.at(1), makeSprite({ 3.0f, 0.0f, 0.0f }));
	}

	TEST_F(SpriteRendererTest, addSecondSheet) {
		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.0f, 0.0f },{ 1.0f, 1.0f } }
		};

		const uint32_t secondSheet = spriteRenderer->loadSpriteSheet(
			"assets/sprites/test.png",
			atlasSprites
			//RenderSpace::World
		);

		uint32_t sc = *(spriteRenderer->addInstanceCollection(secondSheet));

		EXPECT_EQ(secondSheet, 1);

		const auto firstSprite = makeSprite({ 1.0f, 0.0f, 0.0f });
		const auto secondSprite = makeSprite({ 2.0f, 0.0f, 0.0f });

		const auto firstID = spriteRenderer->addSprite(tempSheet, sc, firstSprite);
		const auto secondID = spriteRenderer->addSprite(secondSheet, sc, secondSprite);

		EXPECT_EQ(firstID.sheetIndex, tempSheet);
		EXPECT_EQ(secondID.sheetIndex, secondSheet);

		// IDs are local to their respective sheets.
		EXPECT_EQ(firstID.sheetID, secondID.sheetID);

		const auto firstBatch = spriteRenderer->getBatch(tempSheet, ic1);
		const auto secondBatch = spriteRenderer->getBatch(secondSheet, sc);

		ASSERT_NE(firstBatch, nullptr);
		ASSERT_NE(secondBatch, nullptr);

		ASSERT_EQ(firstBatch->instances.size(), 1);
		ASSERT_EQ(secondBatch->instances.size(), 1);

		EXPECT_EQ(firstBatch->instances.at(0), firstSprite);
		EXPECT_EQ(secondBatch->instances.at(0), secondSprite);

		// Deleting from one sheet must not affect the other.
		ASSERT_TRUE(spriteRenderer->removeSprite(firstID));

		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1).value(), 0);
		EXPECT_EQ(spriteRenderer->getBatchAmount(secondSheet, sc).value(), 1);
		EXPECT_EQ(secondBatch->instances.at(0), secondSprite);
	}

	TEST_F(SpriteRendererTest, emptyBatchForNewSheet) {
		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.0f, 0.0f },{ 1.0f, 1.0f } }
		};

		const uint32_t secondSheet = spriteRenderer->loadSpriteSheet(
			"assets/sprites/test.png",
			atlasSprites
			//RenderSpace::World
		);
		uint32_t sc = *spriteRenderer->addInstanceCollection(secondSheet);

		const auto amount = spriteRenderer->getBatchAmount(secondSheet, sc);
		ASSERT_TRUE(amount.has_value());
		EXPECT_EQ(amount.value(), 0);

		const auto batch = spriteRenderer->getBatch(secondSheet, ic1);
		ASSERT_NE(batch, nullptr);
		EXPECT_TRUE(batch->instances.empty());
	}

	TEST_F(SpriteRendererTest, invalidSheetIndex) {
		constexpr uint32_t invalidSheet = 999;
		std::optional<uint32_t> invalidIC = spriteRenderer->addInstanceCollection(invalidSheet);
		EXPECT_FALSE(
			invalidIC.has_value()
		);

		uint32_t invalid = 1;
		EXPECT_FALSE(
			spriteRenderer->getBatchAmount(tempSheet, invalid).has_value()
		);

		EXPECT_EQ(spriteRenderer->getBatch(invalidSheet, invalid), nullptr);

		EXPECT_FALSE(
			spriteRenderer->removeSprite({ invalidSheet, 0 })
		);
	}

	TEST_F(SpriteRendererTest, getSprite) {
		constexpr glm::vec3 ZERO = { 0.0f, 0.0f, 0.0f };
		auto sprite = spriteRenderer->addSprite(
			tempSheet, ic1, { ZERO }
		);
		EXPECT_EQ(spriteRenderer->getSprite(sprite)->position, ZERO);

		constexpr glm::vec3 ONE = { 1.0f, 1.0f, 1.0f };
		spriteRenderer->getSprite(sprite)->position = ONE;
		EXPECT_EQ(spriteRenderer->getSprite(sprite)->position, ONE);

		for (size_t i = 0; i < 100; ++i) {
			spriteRenderer->addSprite(tempSheet, ic1, makeSprite());
		}

		spriteRenderer->getSprite(sprite)->position = ONE;
		EXPECT_EQ(spriteRenderer->getSprite(sprite)->position, ONE);

		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1), 101);

		constexpr glm::vec3 TWO = { 2.0f, 2.0f, 2.0f };
		spriteRenderer->getSprite(sprite)->position = TWO;
		EXPECT_EQ(spriteRenderer->getSprite(sprite)->position, TWO);

		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1), 101);
	}

	TEST_F(SpriteRendererTest, batchModifiable) {
		constexpr uint32_t columns = 10;
		constexpr uint32_t rows = 10;
		constexpr float spacing = 0.5f;

		const std::vector<glm::vec4> tints = {
			{ 1.0f, 0.5f, 0.5f, 1.0f }, // Pink
			{ 0.5f, 1.0f, 0.5f, 1.0f }, // Green
			{ 0.5f, 0.5f, 1.0f, 1.0f }, // Blue
			{ 1.0f, 1.0f, 0.5f, 1.0f }, // Yellow
			{ 1.0f, 0.5f, 1.0f, 1.0f }, // Purple
			{ 0.5f, 1.0f, 1.0f, 1.0f }, // Cyan
		};

		//instances.reserve(columns * rows);
		std::vector<SpriteInstance> expectedInstances;
		for (uint32_t y = 0; y < rows; ++y) {
			for (uint32_t x = 0; x < columns; ++x) {
				uint32_t index = y * columns + x;

				glm::vec4 tint = index < 4
					? glm::vec4(1.0f)
					: tints[(static_cast<unsigned long long>(index) - 4) % tints.size()];

				SpriteInstance instance = {
						{ 4.0f + x * spacing, 1.0f + y * spacing, 0.5f },
						{ 0.5f, 0.5f },
						0.0f,
						tint,
						index % 4
				};

				expectedInstances.push_back(instance);

				auto sprite = spriteRenderer->addSprite(
					tempSheet,
					ic1,
					instance
				);
				EXPECT_EQ(sprite.sheetIndex, 0);
				EXPECT_EQ(sprite.instanceIndex, ic1);
				EXPECT_EQ(sprite.sheetID, index);
			}
		}

		auto batch = spriteRenderer->getBatch(tempSheet, ic1);

		EXPECT_EQ(batch->instances.size(), rows * columns);
		EXPECT_EQ(batch->space, RenderSpace::World);

		//SpriteInstance expectedDefault = makeSprite();
		for (size_t i = 0; i < columns * rows; ++i) {
            EXPECT_EQ(batch->instances[i], expectedInstances[i]);
		}

		glm::vec3 expected = { 100.0f, 100.0f, 100.0f };
		expectedInstances[columns * rows - 1].position = expected;
		batch->instances[columns * rows - 1].position = expected;
		EXPECT_EQ(
			batch->instances[columns*rows-1].position,
			expectedInstances[columns*rows-1].position
		);
	}
}

