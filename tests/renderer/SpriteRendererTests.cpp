// SpriteRendererTests.cpp
#include <gtest/gtest.h>

#include <memory>

#include "renderer/SpriteRenderer.h"
#include "renderer/RenderPassManager.h"
#include "Vulkan/VkContext.h"
#include "resources/Buffer.h"
#include "resources/Image.h"
#include "types/CameraUBO.h"
#include "types/Camera3dUBO.h"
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
#include <functional>
#include <stdexcept>
#include <types/SceneSheet.h>


namespace RendererTests {
	class SpriteRendererTest : public ::testing::Test {
	protected:
		GLFWwindow* window = nullptr;

		VkContext ctxt;
		RenderPassManager renderPassManager;

		std::unique_ptr<SpriteRenderer> spriteRenderer;
		std::unique_ptr<Image> depthImage;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> uniformBuffers;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> uniformBuffers2;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> uniformBuffers3;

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

			VkExtent2D extent = ctxt.getSwapChainExtent();
			depthImage = std::make_unique<Image>(
				ctxt,
				extent.width,
				extent.height,
				VK_FORMAT_D32_SFLOAT,
				VK_IMAGE_TILING_OPTIMAL,
				VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
				VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
				VK_IMAGE_ASPECT_DEPTH_BIT
			);

			// Uniform buffers
			createUniformBuffers();
			createUniformBuffers2();
			createUniformBuffers3();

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
				uniformBuffers2,
				uniformBuffers3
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
			for (auto& buffer : uniformBuffers3) {
				buffer.reset();
			}

			depthImage.reset();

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

		void createUniformBuffers3() {
			for (size_t i = 0; i < VkContext::MAX_FRAMES_IN_FLIGHT; i++) {
				uniformBuffers3[i] = std::make_unique<Buffer>(
					ctxt,
					sizeof(Camera3dUBO),
					VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
					| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				);
				Camera3dUBO ubo{
					.view = glm::mat4(1.0f),
					.projection = glm::perspective(
						glm::radians(45.0f),
						static_cast<float>(ctxt.getSwapChainExtent().width)
							/ static_cast<float>(ctxt.getSwapChainExtent().height),
						0.1f,
						100.0f
					),
					.right = glm::vec4(1.0f, 0.0f, 0.0f, 0.0f),
					.up = glm::vec4(0.0f, 1.0f, 0.0f, 0.0f)
				};
				uniformBuffers3[i]->write(&ubo, sizeof(ubo), 0);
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

		// Records draw commands inside a render pass backed by a
		// framebuffer created from the first swapchain image view,
		// mirroring how Renderer::recordCommandBuffer drives the
		// sprite renderer. The command buffer is only recorded,
		// not submitted, so this verifies recording does not throw.
		void recordInRenderPass(
			const std::function<void(VkCommandBuffer, uint32_t)>& draw,
			uint32_t currentFrame = 0
		) {
			VkCommandBuffer commandBuffer = ctxt.getCommandBuffer(currentFrame);
			ASSERT_EQ(vkResetCommandBuffer(commandBuffer, 0), VK_SUCCESS);

			VkCommandBufferBeginInfo beginInfo{
				.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
			};
			ASSERT_EQ(vkBeginCommandBuffer(commandBuffer, &beginInfo), VK_SUCCESS);

			VkImageView attachments[] = {
				ctxt.getSwapChainImageViews()[0],
				depthImage->getView()
			};

			VkFramebuffer framebuffer = VK_NULL_HANDLE;
			VkFramebufferCreateInfo framebufferInfo{
				.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
				.renderPass = renderPassManager.getMainRenderPass(),
				.attachmentCount = 2,
				.pAttachments = attachments,
				.width = ctxt.getSwapChainExtent().width,
				.height = ctxt.getSwapChainExtent().height,
				.layers = 1
			};
			ASSERT_EQ(
				vkCreateFramebuffer(
					ctxt.getDevice(),
					&framebufferInfo,
					nullptr,
					&framebuffer
				),
				VK_SUCCESS
			);

			VkClearValue clearValues[2] = {
				{ .color = {{ 0.05f, 0.05f, 0.08f, 1.0f }} },
				{ .depthStencil = { 1.0f, 0 } }
			};
			VkRenderPassBeginInfo renderPassInfo{
				.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
				.renderPass = renderPassManager.getMainRenderPass(),
				.framebuffer = framebuffer,
				.renderArea = {
					.offset = { 0, 0 },
					.extent = ctxt.getSwapChainExtent()
				},
				.clearValueCount = 2,
				.pClearValues = clearValues
			};
			vkCmdBeginRenderPass(
				commandBuffer,
				&renderPassInfo,
				VK_SUBPASS_CONTENTS_INLINE
			);

			draw(commandBuffer, currentFrame);

			vkCmdEndRenderPass(commandBuffer);
			ASSERT_EQ(vkEndCommandBuffer(commandBuffer), VK_SUCCESS);
			vkDestroyFramebuffer(ctxt.getDevice(), framebuffer, nullptr);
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

	TEST_F(SpriteRendererTest, addInstanceCollectionWithScreenSpace) {
		auto screenOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::Screen
		);
		ASSERT_TRUE(screenOpt.has_value());
		uint32_t screen = *screenOpt;
		EXPECT_NE(screen, ic1);

		auto amount = spriteRenderer->getBatchAmount(tempSheet, screen);
		ASSERT_TRUE(amount.has_value());
		EXPECT_EQ(amount.value(), 0);

		auto batch = spriteRenderer->getBatch(tempSheet, screen);
		ASSERT_NE(batch, nullptr);
		EXPECT_EQ(batch->space, RenderSpace::Screen);
		EXPECT_TRUE(batch->instances.empty());

		const auto instance = makeSprite({ 1.0f, 2.0f, 3.0f });
		auto id = spriteRenderer->addSprite(tempSheet, screen, instance);
		EXPECT_EQ(id.sheetIndex, tempSheet);
		EXPECT_EQ(id.instanceIndex, screen);

		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, screen).value(), 1);
		EXPECT_EQ(batch->instances.at(0), instance);
	}

	TEST_F(SpriteRendererTest, loadSpriteSheetThrowsWhenSpritesEmpty) {
		EXPECT_THROW(
			spriteRenderer->loadSpriteSheet(
				"assets/sprites/test.png",
				std::vector<SpriteUV>{}
			),
			std::invalid_argument
		);

		// The failed load must not consume a sheet index.
		const std::vector<SpriteUV> singleSprite = {
			{ { 0.0f, 0.0f }, { 1.0f, 1.0f } }
		};
		EXPECT_EQ(
			spriteRenderer->loadSpriteSheet(
				"assets/sprites/test.png",
				singleSprite
			),
			1
		);
	}

	TEST_F(SpriteRendererTest, loadSpriteSheetWithCustomMaxInstances) {
		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.0f, 0.0f }, { 1.0f, 1.0f } }
		};
		uint32_t sheet = spriteRenderer->loadSpriteSheet(
			"assets/sprites/test.png",
			atlasSprites,
			2
		);
		auto collectionOpt = spriteRenderer->addInstanceCollection(sheet);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		EXPECT_NO_THROW(spriteRenderer->addSprite(
			sheet, collection, makeSprite({ 0.0f, 0.0f, 0.0f })
		));
		EXPECT_NO_THROW(spriteRenderer->addSprite(
			sheet, collection, makeSprite({ 1.0f, 0.0f, 0.0f })
		));
		EXPECT_THROW(
			spriteRenderer->addSprite(
				sheet, collection, makeSprite({ 2.0f, 0.0f, 0.0f })
			),
			std::length_error
		);
		EXPECT_EQ(
			spriteRenderer->getBatchAmount(sheet, collection).value(),
			2
		);
	}

	TEST_F(SpriteRendererTest, loadSpriteSheetDefaultsTo252Instances) {
		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.0f, 0.0f }, { 1.0f, 1.0f } }
		};
		uint32_t sheet = spriteRenderer->loadSpriteSheet(
			"assets/sprites/test.png",
			atlasSprites
		);
		auto collectionOpt = spriteRenderer->addInstanceCollection(sheet);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		for (uint32_t i = 0; i < 252; ++i) {
			EXPECT_NO_THROW(spriteRenderer->addSprite(
				sheet,
				collection,
				makeSprite({ static_cast<float>(i), 0.0f, 0.0f })
			));
		}
		EXPECT_THROW(
			spriteRenderer->addSprite(
				sheet, collection, makeSprite({ 252.0f, 0.0f, 0.0f })
			),
			std::length_error
		);
		EXPECT_EQ(
			spriteRenderer->getBatchAmount(sheet, collection).value(),
			252
		);
	}

	TEST_F(SpriteRendererTest, addSpriteThrowsWhenSpriteIndexOutOfRange) {
		// The fixture atlas has four sprites, so indices 0-3 are valid.
		EXPECT_THROW(
			spriteRenderer->addSprite(
				tempSheet,
				ic1,
				makeSprite(
					{ 0.0f, 0.0f, 0.0f },
					{ 1.0f, 1.0f },
					0.0f,
					{ 1.0f, 1.0f, 1.0f, 1.0f },
					4
				)
			),
			std::out_of_range
		);
		EXPECT_THROW(
			spriteRenderer->addSprite(
				tempSheet,
				ic1,
				makeSprite(
					{ 0.0f, 0.0f, 0.0f },
					{ 1.0f, 1.0f },
					0.0f,
					{ 1.0f, 1.0f, 1.0f, 1.0f },
					UINT32_MAX
				)
			),
			std::out_of_range
		);
		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1).value(), 0);
	}

	TEST_F(SpriteRendererTest, getSpriteReturnsNullptrForInvalidIds) {
		EXPECT_EQ(
			spriteRenderer->getSprite({ 999, ic1, 0 }),
			nullptr
		);
		EXPECT_EQ(
			spriteRenderer->getSprite({ tempSheet, ic1, UINT32_MAX }),
			nullptr
		);
		EXPECT_EQ(
			spriteRenderer->getSprite({ tempSheet, ic1, 999 }),
			nullptr
		);

		auto id = spriteRenderer->addSprite(
			tempSheet, ic1, makeSprite({ 1.0f, 2.0f, 3.0f })
		);
		ASSERT_NE(spriteRenderer->getSprite(id), nullptr);
		ASSERT_TRUE(spriteRenderer->removeSprite(id));
		EXPECT_EQ(spriteRenderer->getSprite(id), nullptr);
	}

	TEST_F(SpriteRendererTest, removeSpriteReturnsFalseForUnknownIds) {
		EXPECT_FALSE(spriteRenderer->removeSprite({ tempSheet, ic1, UINT32_MAX }));
		EXPECT_FALSE(spriteRenderer->removeSprite({ tempSheet, ic1, 999 }));
		EXPECT_FALSE(spriteRenderer->removeSprite({ 999, ic1, 0 }));
	}

	TEST_F(SpriteRendererTest, getBatchAndBatchAmountReturnNullForInvalidIndices) {
		EXPECT_FALSE(spriteRenderer->getBatchAmount(999, ic1).has_value());
		EXPECT_FALSE(spriteRenderer->getBatchAmount(tempSheet, 999).has_value());
		EXPECT_EQ(spriteRenderer->getBatch(999, ic1), nullptr);
		EXPECT_EQ(spriteRenderer->getBatch(tempSheet, 999), nullptr);
		EXPECT_EQ(spriteRenderer->getBatch(999, 999), nullptr);
	}

	TEST_F(SpriteRendererTest, updateInstanceBuffersAfterAddingSprites) {
		// Empty collections are safe to update for every frame.
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(spriteRenderer->updateInstanceBuffers(frame));
		}

		spriteRenderer->addSprite(tempSheet, ic1, makeSprite({ 1.0f, 0.0f, 0.0f }));
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(spriteRenderer->updateInstanceBuffers(frame));
		}
		// A second update after the dirty flags are cleared is a no-op.
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(spriteRenderer->updateInstanceBuffers(frame));
		}
	}

	TEST_F(SpriteRendererTest, reinitializePreservesSheetsAndCollections) {
		auto id = spriteRenderer->addSprite(
			tempSheet, ic1, makeSprite({ 1.0f, 2.0f, 3.0f })
		);
		EXPECT_NO_THROW(spriteRenderer->reinitialize());

		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1).value(), 1);
		ASSERT_NE(spriteRenderer->getSprite(id), nullptr);
		EXPECT_EQ(spriteRenderer->getSprite(id)->position, glm::vec3(1.0f, 2.0f, 3.0f));

		spriteRenderer->addSprite(tempSheet, ic1, makeSprite({ 4.0f, 0.0f, 0.0f }));
		EXPECT_EQ(spriteRenderer->getBatchAmount(tempSheet, ic1).value(), 2);
		EXPECT_NO_THROW(spriteRenderer->updateInstanceBuffers(0));
	}

	TEST_F(SpriteRendererTest, drawRecordsWorldSprites) {
		spriteRenderer->addSprite(tempSheet, ic1, makeSprite({ 1.0f, 0.0f, 0.0f }));
		spriteRenderer->updateInstanceBuffers(0);

		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->draw(commandBuffer, frame);
			}
		);

		std::vector<SceneSheet> toDraw = {
			{ tempSheet, { ic1 } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->draw(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(toDraw)
				);
			}
		);

		// An empty selection records no draws.
		std::vector<SceneSheet> empty;
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->draw(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(empty)
				);
			}
		);

		// An out-of-range sheet in the selection stops the loop
		// instead of dereferencing a sheet.
		std::vector<SceneSheet> invalid = {
			{ 999, { 0 } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->draw(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(invalid)
				);
			}
		);
	}

	TEST_F(SpriteRendererTest, drawScreenSpaceThrowsForWorldCollection) {
		// The space check happens before any command is recorded,
		// so a null command buffer is safe here.
		std::vector<SceneSheet> world = {
			{ tempSheet, { ic1 } }
		};
		EXPECT_THROW(
			spriteRenderer->drawScreenSpace(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(world)
			),
			std::runtime_error
		);

		// Out-of-range sheets and empty screen collections return
		// without recording commands.
		std::vector<SceneSheet> invalid = {
			{ 999, { 0 } }
		};
		EXPECT_NO_THROW(
			spriteRenderer->drawScreenSpace(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(invalid)
			)
		);

		auto screenOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::Screen
		);
		ASSERT_TRUE(screenOpt.has_value());
		std::vector<SceneSheet> emptyScreen = {
			{ tempSheet, { *screenOpt } }
		};
		EXPECT_NO_THROW(
			spriteRenderer->drawScreenSpace(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(emptyScreen)
			)
		);
	}

	TEST_F(SpriteRendererTest, drawScreenSpaceRecordsScreenSprites) {
		auto firstScreenOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::Screen
		);
		ASSERT_TRUE(firstScreenOpt.has_value());
		uint32_t firstScreen = *firstScreenOpt;
		spriteRenderer->addSprite(tempSheet, firstScreen, makeSprite({ 1.0f, 0.0f, 0.0f }));

		auto secondScreenOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::Screen
		);
		ASSERT_TRUE(secondScreenOpt.has_value());
		uint32_t secondScreen = *secondScreenOpt;
		spriteRenderer->addSprite(tempSheet, secondScreen, makeSprite({ 2.0f, 0.0f, 0.0f }));

		spriteRenderer->updateInstanceBuffers(0);

		std::vector<SceneSheet> screenDraw = {
			{ tempSheet, { firstScreen, secondScreen } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->drawScreenSpace(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(screenDraw)
				);
			}
		);
	}

	TEST_F(SpriteRendererTest, drawWorld3dThrowsForWorldCollection) {
		// The space check happens before any command is recorded,
		// so a null command buffer is safe here.
		std::vector<SceneSheet> world = {
			{ tempSheet, { ic1 } }
		};
		EXPECT_THROW(
			spriteRenderer->drawWorld3d(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(world)
			),
			std::runtime_error
		);

		// Out-of-range sheets and empty world3d collections return
		// without recording commands.
		std::vector<SceneSheet> invalid = {
			{ 999, { 0 } }
		};
		EXPECT_NO_THROW(
			spriteRenderer->drawWorld3d(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(invalid)
			)
		);

		auto world3dOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::World3d
		);
		ASSERT_TRUE(world3dOpt.has_value());
		std::vector<SceneSheet> emptyWorld3d = {
			{ tempSheet, { *world3dOpt } }
		};
		EXPECT_NO_THROW(
			spriteRenderer->drawWorld3d(
				VK_NULL_HANDLE,
				0,
				std::span<const SceneSheet>(emptyWorld3d)
			)
		);
	}

	TEST_F(SpriteRendererTest, drawWorld3dRecordsWorld3dSprites) {
		auto firstWorld3dOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::World3d
		);
		ASSERT_TRUE(firstWorld3dOpt.has_value());
		uint32_t firstWorld3d = *firstWorld3dOpt;
		spriteRenderer->addSprite(tempSheet, firstWorld3d, makeSprite({ 0.0f, 0.0f, 1.5f }));

		auto secondWorld3dOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::World3d
		);
		ASSERT_TRUE(secondWorld3dOpt.has_value());
		uint32_t secondWorld3d = *secondWorld3dOpt;
		spriteRenderer->addSprite(tempSheet, secondWorld3d, makeSprite({ 0.0f, 0.0f, -1.5f }));

		spriteRenderer->updateInstanceBuffers(0);

		std::vector<SceneSheet> world3dDraw = {
			{ tempSheet, { firstWorld3d, secondWorld3d } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->drawWorld3d(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(world3dDraw)
				);
			}
		);

		// The 2D draw() skips World3d collections instead of
		// drawing them with the world pipeline.
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->draw(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(world3dDraw)
				);
			}
		);
	}

	TEST_F(SpriteRendererTest, drawWorld3dRecordsOverlappingSpritesInEitherOrder) {
		// Front and behind sprites at the same screen position:
		// depth (test + write, LESS) decides which is visible,
		// not the order they are drawn in. Recording both orders
		// pins that drawWorld3d accepts either; occlusion itself
		// is resolved at rasterization, not observable via
		// command-buffer recording.
		auto frontOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::World3d
		);
		ASSERT_TRUE(frontOpt.has_value());
		uint32_t front = *frontOpt;
		spriteRenderer->addSprite(tempSheet, front, makeSprite({ 0.0f, 0.0f, 1.5f }));

		auto behindOpt = spriteRenderer->addInstanceCollection(
			tempSheet,
			RenderSpace::World3d
		);
		ASSERT_TRUE(behindOpt.has_value());
		uint32_t behind = *behindOpt;
		spriteRenderer->addSprite(tempSheet, behind, makeSprite({ 0.0f, 0.0f, -1.5f }));

		spriteRenderer->updateInstanceBuffers(0);

		std::vector<SceneSheet> frontFirst = {
			{ tempSheet, { front, behind } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->drawWorld3d(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(frontFirst)
				);
			}
		);

		std::vector<SceneSheet> behindFirst = {
			{ tempSheet, { behind, front } }
		};
		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				spriteRenderer->drawWorld3d(
					commandBuffer,
					frame,
					std::span<const SceneSheet>(behindFirst)
				);
			}
		);
	}

	TEST_F(SpriteRendererTest, cleanupClearsSheets) {
		spriteRenderer->addSprite(tempSheet, ic1, makeSprite());
		EXPECT_NO_THROW(spriteRenderer->cleanup());

		EXPECT_FALSE(spriteRenderer->getBatchAmount(tempSheet, ic1).has_value());
		EXPECT_EQ(spriteRenderer->getBatch(tempSheet, ic1), nullptr);
		EXPECT_FALSE(spriteRenderer->addInstanceCollection(tempSheet).has_value());
		EXPECT_EQ(spriteRenderer->getSprite({ tempSheet, ic1, 0 }), nullptr);
		EXPECT_FALSE(spriteRenderer->removeSprite({ tempSheet, ic1, 0 }));

		// Cleanup is idempotent; TearDown calls it again.
		EXPECT_NO_THROW(spriteRenderer->cleanup());
	}

	TEST_F(SpriteRendererTest, loadAndUseSheetBeforeInitialize) {
		auto local = std::make_unique<SpriteRenderer>(ctxt, renderPassManager);

		const std::vector<SpriteUV> atlasSprites = {
			{ { 0.0f, 0.0f }, { 1.0f, 1.0f } }
		};
		uint32_t sheet = local->loadSpriteSheet(
			"assets/sprites/test.png",
			atlasSprites
		);
		EXPECT_EQ(sheet, 0);

		auto collectionOpt = local->addInstanceCollection(sheet);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		auto id = local->addSprite(
			sheet, collection, makeSprite({ 1.0f, 2.0f, 3.0f })
		);
		EXPECT_EQ(id.sheetIndex, sheet);
		EXPECT_EQ(id.instanceIndex, collection);

		local->initialize(uniformBuffers, uniformBuffers2, uniformBuffers3);
		EXPECT_EQ(local->getBatchAmount(sheet, collection).value(), 1);
		EXPECT_NO_THROW(local->updateInstanceBuffers(0));

		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				local->draw(commandBuffer, frame);
			}
		);

		local->cleanup();
	}
}

