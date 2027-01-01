// MeshRendererTests.cpp
#include <gtest/gtest.h>

#include <memory>
#include <array>
#include <cstdint>
#include <vector>
#include <functional>
#include <optional>
#include <stdexcept>

#include "renderer/MeshRenderer.h"
#include "renderer/RenderPassManager.h"
#include "Vulkan/VkContext.h"
#include "resources/Buffer.h"
#include "resources/Image.h"
#include "types/CameraUBO.h"
#include "types/MeshVertex.h"
#include "types/MeshInstance.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vulkan/vulkan_core.h>

namespace RendererTests {
	class MeshRendererTest : public ::testing::Test {
	protected:
		GLFWwindow* window = nullptr;

		VkContext ctxt;
		RenderPassManager renderPassManager;

		std::unique_ptr<MeshRenderer> meshRenderer;
		std::unique_ptr<Image> depthImage;

		std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		> meshUniformBuffers;

		uint32_t meshIndex = 0;
		uint32_t ic1 = 0;

		void SetUp() override {
			ASSERT_TRUE(glfwInit());

			glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
			glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

			window = glfwCreateWindow(
				800,
				600,
				"MeshRenderer Tests",
				nullptr,
				nullptr
			);
			ASSERT_NE(window, nullptr);

			ctxt.initialize(window);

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

			createUniformBuffers();

			meshRenderer = std::make_unique<MeshRenderer>(
				ctxt,
				renderPassManager
			);

			meshIndex = meshRenderer->loadMesh(
				makeTriangleVertices(),
				makeTriangleIndices()
			);

			auto collectionOpt = meshRenderer->addInstanceCollection(meshIndex);
			ASSERT_TRUE(collectionOpt.has_value());
			ic1 = *collectionOpt;

			meshRenderer->initialize(meshUniformBuffers);
		}

		void TearDown() override {
			if (meshRenderer) {
				meshRenderer->cleanup();
				meshRenderer.reset();
			}

			for (auto& buffer : meshUniformBuffers) {
				buffer.reset();
			}

			depthImage.reset();

			renderPassManager.cleanup();
			ctxt.cleanup();

			if (window) {
				glfwDestroyWindow(window);
				window = nullptr;
			}

			glfwTerminate();
		}

		void createUniformBuffers() {
			VkExtent2D extent = ctxt.getSwapChainExtent();
			for (size_t i = 0; i < VkContext::MAX_FRAMES_IN_FLIGHT; i++) {
				meshUniformBuffers[i] = std::make_unique<Buffer>(
					ctxt,
					sizeof(CameraUBO),
					VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
					VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
					| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
				);
				CameraUBO ubo{
					.view = glm::mat4(1.0f),
					.projection = glm::perspectiveRH_ZO(
						glm::radians(45.0f),
						static_cast<float>(extent.width)
							/ static_cast<float>(extent.height),
						0.1f,
						100.0f
					)
				};
				meshUniformBuffers[i]->write(&ubo, sizeof(ubo), 0);
			}
		}

		static std::vector<MeshVertex> makeTriangleVertices() {
			return {
				{ { -0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } },
				{ {  0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } },
				{ {  0.0f,  0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.5f, 1.0f } },
			};
		}

		static std::vector<uint32_t> makeTriangleIndices() {
			return { 0, 1, 2 };
		}

		static MeshInstance makeMeshInstance(
			glm::vec3 translation = { 0.0f, 0.0f, 0.0f },
			glm::vec4 tint = { 1.0f, 1.0f, 1.0f, 1.0f }
		) {
			return {
				glm::translate(glm::mat4(1.0f), translation),
				tint
			};
		}

		// Records draw commands inside a render pass backed by a
		// framebuffer with color + depth attachments, mirroring how
		// Renderer::recordCommandBuffer drives the mesh renderer.
		// The command buffer is only recorded, not submitted, so this
		// verifies recording does not throw.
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

			VkViewport viewport{
				.x = 0.0f,
				.y = 0.0f,
				.width = static_cast<float>(ctxt.getSwapChainExtent().width),
				.height = static_cast<float>(ctxt.getSwapChainExtent().height),
				.minDepth = 0.0f,
				.maxDepth = 1.0f
			};
			VkRect2D scissor{
				.offset = { 0, 0 },
				.extent = ctxt.getSwapChainExtent()
			};
			vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
			vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

			draw(commandBuffer, currentFrame);

			vkCmdEndRenderPass(commandBuffer);
			ASSERT_EQ(vkEndCommandBuffer(commandBuffer), VK_SUCCESS);
			vkDestroyFramebuffer(ctxt.getDevice(), framebuffer, nullptr);
		}
	};

	TEST_F(MeshRendererTest, initializesSuccessfully) {
		EXPECT_NE(meshRenderer, nullptr);
		EXPECT_EQ(meshIndex, 0);
	}

	TEST_F(MeshRendererTest, loadMeshReturnsSequentialIndices) {
		uint32_t second = meshRenderer->loadMesh(
			makeTriangleVertices(),
			makeTriangleIndices()
		);
		EXPECT_EQ(second, 1);

		auto collectionOpt = meshRenderer->addInstanceCollection(second);
		ASSERT_TRUE(collectionOpt.has_value());
		EXPECT_EQ(*collectionOpt, 0);
		EXPECT_EQ(meshRenderer->getBatchAmount(second, *collectionOpt).value(), 0);
	}

	TEST_F(MeshRendererTest, addMeshStoresInstances) {
		const std::vector<MeshInstance> expected = {
			makeMeshInstance({ 0.0f, 0.0f, 0.0f }),
			makeMeshInstance({ 1.0f, 0.0f, 0.0f }, { 1.0f, 0.5f, 0.5f, 1.0f }),
			makeMeshInstance({ 2.0f, 0.0f, 0.0f }, { 0.5f, 1.0f, 0.5f, 1.0f }),
		};

		std::vector<MeshID> ids;
		for (const auto& instance : expected) {
			auto id = meshRenderer->addMesh(meshIndex, ic1, instance);
			EXPECT_EQ(id.meshIndex, meshIndex);
			EXPECT_EQ(id.collectionIndex, ic1);
			ids.push_back(id);
		}

		EXPECT_EQ(ids[0].instanceID, 0);
		EXPECT_EQ(ids[1].instanceID, 1);
		EXPECT_EQ(ids[2].instanceID, 2);

		ASSERT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 3);
		auto batch = meshRenderer->getBatch(meshIndex, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 3);
		for (size_t j = 0; j < expected.size(); ++j) {
			EXPECT_EQ(batch->instances[j], expected[j]);
		}
	}

	TEST_F(MeshRendererTest, loadMeshThrowsWhenVerticesEmpty) {
		EXPECT_THROW(
			meshRenderer->loadMesh(std::vector<MeshVertex>{}, { 0, 1, 2 }),
			std::invalid_argument
		);
		EXPECT_THROW(
			meshRenderer->loadMesh(makeTriangleVertices(), std::vector<uint32_t>{}),
			std::invalid_argument
		);

		// Failed loads do not consume a mesh index.
		EXPECT_EQ(
			meshRenderer->loadMesh(makeTriangleVertices(), makeTriangleIndices()),
			1
		);
	}

	TEST_F(MeshRendererTest, addMeshThrowsWhenCapacityExceeded) {
		uint32_t smallMesh = meshRenderer->loadMesh(
			makeTriangleVertices(),
			makeTriangleIndices(),
			2
		);
		auto collectionOpt = meshRenderer->addInstanceCollection(smallMesh);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		EXPECT_NO_THROW(meshRenderer->addMesh(
			smallMesh, collection, makeMeshInstance({ 0.0f, 0.0f, 0.0f })
		));
		EXPECT_NO_THROW(meshRenderer->addMesh(
			smallMesh, collection, makeMeshInstance({ 1.0f, 0.0f, 0.0f })
		));
		EXPECT_THROW(
			meshRenderer->addMesh(
				smallMesh, collection, makeMeshInstance({ 2.0f, 0.0f, 0.0f })
			),
			std::length_error
		);
		EXPECT_EQ(meshRenderer->getBatchAmount(smallMesh, collection).value(), 2);
	}

	TEST_F(MeshRendererTest, deleteMeshMiddle) {
		const std::vector<MeshInstance> instances = {
			makeMeshInstance({ 1.0f, 1.0f, 0.0f }),
			makeMeshInstance({ 2.0f, 2.0f, 0.0f }),
			makeMeshInstance({ 3.0f, 3.0f, 0.0f }),
			makeMeshInstance({ 4.0f, 4.0f, 0.0f })
		};

		std::vector<MeshID> ids;
		for (const auto& instance : instances) {
			ids.push_back(meshRenderer->addMesh(meshIndex, ic1, instance));
		}

		ASSERT_TRUE(meshRenderer->removeMesh(ids[1]));

		auto batch = meshRenderer->getBatch(meshIndex, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 3);

		// The last instance is moved into the removed location.
		EXPECT_EQ(batch->instances.at(0), instances[0]);
		EXPECT_EQ(batch->instances.at(1), instances[3]);
		EXPECT_EQ(batch->instances.at(2), instances[2]);

		EXPECT_FALSE(meshRenderer->removeMesh(ids[1]));

		EXPECT_TRUE(meshRenderer->removeMesh(ids[0]));
		EXPECT_TRUE(meshRenderer->removeMesh(ids[3]));
		EXPECT_TRUE(meshRenderer->removeMesh(ids[2]));
		EXPECT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 0);
	}

	TEST_F(MeshRendererTest, deleteFirstMesh) {
		const auto first = makeMeshInstance({ 1.0f, 0.0f, 0.0f });
		const auto second = makeMeshInstance({ 2.0f, 0.0f, 0.0f });
		const auto third = makeMeshInstance({ 3.0f, 0.0f, 0.0f });

		const auto firstID = meshRenderer->addMesh(meshIndex, ic1, first);
		const auto secondID = meshRenderer->addMesh(meshIndex, ic1, second);
		const auto thirdID = meshRenderer->addMesh(meshIndex, ic1, third);

		ASSERT_TRUE(meshRenderer->removeMesh(firstID));

		const auto batch = meshRenderer->getBatch(meshIndex, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 2);
		EXPECT_EQ(batch->instances.at(0), third);
		EXPECT_EQ(batch->instances.at(1), second);

		EXPECT_TRUE(meshRenderer->removeMesh(secondID));
		EXPECT_EQ(batch->instances.size(), 1);
		EXPECT_TRUE(meshRenderer->removeMesh(thirdID));
		EXPECT_EQ(batch->instances.size(), 0);
	}

	TEST_F(MeshRendererTest, deleteOnlyMesh) {
		const auto id = meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance());

		ASSERT_TRUE(meshRenderer->removeMesh(id));

		ASSERT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 0);
		const auto batch = meshRenderer->getBatch(meshIndex, ic1);
		ASSERT_NE(batch, nullptr);
		EXPECT_TRUE(batch->instances.empty());

		EXPECT_FALSE(meshRenderer->removeMesh(id));
	}

	TEST_F(MeshRendererTest, addAfterDeletionUsesNewID) {
		const auto first = meshRenderer->addMesh(
			meshIndex, ic1, makeMeshInstance({ 1.0f, 0.0f, 0.0f })
		);
		const auto second = meshRenderer->addMesh(
			meshIndex, ic1, makeMeshInstance({ 2.0f, 0.0f, 0.0f })
		);

		ASSERT_TRUE(meshRenderer->removeMesh(first));

		const auto third = meshRenderer->addMesh(
			meshIndex, ic1, makeMeshInstance({ 3.0f, 0.0f, 0.0f })
		);

		EXPECT_EQ(third.meshIndex, meshIndex);
		EXPECT_EQ(third.collectionIndex, ic1);
		EXPECT_EQ(third.instanceID, 2);
		EXPECT_NE(third.instanceID, first.instanceID);
		EXPECT_NE(third.instanceID, second.instanceID);

		const auto batch = meshRenderer->getBatch(meshIndex, ic1);
		ASSERT_NE(batch, nullptr);
		ASSERT_EQ(batch->instances.size(), 2);
		EXPECT_EQ(batch->instances.at(0), makeMeshInstance({ 2.0f, 0.0f, 0.0f }));
		EXPECT_EQ(batch->instances.at(1), makeMeshInstance({ 3.0f, 0.0f, 0.0f }));
	}

	TEST_F(MeshRendererTest, getMesh) {
		auto id = meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance());
		ASSERT_NE(meshRenderer->getMesh(id), nullptr);
		EXPECT_EQ(meshRenderer->getMesh(id)->tint, glm::vec4(1.0f));

		MeshInstance translated = makeMeshInstance({ 1.0f, 2.0f, 3.0f });
		*meshRenderer->getMesh(id) = translated;
		EXPECT_EQ(*meshRenderer->getMesh(id), translated);

		for (size_t i = 0; i < 100; ++i) {
			meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance());
		}
		EXPECT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 101);
		EXPECT_EQ(*meshRenderer->getMesh(id), translated);
	}

	TEST_F(MeshRendererTest, getMeshReturnsNullptrForInvalidIds) {
		EXPECT_EQ(meshRenderer->getMesh({ 999, ic1, 0 }), nullptr);
		EXPECT_EQ(meshRenderer->getMesh({ meshIndex, ic1, UINT32_MAX }), nullptr);
		EXPECT_EQ(meshRenderer->getMesh({ meshIndex, ic1, 999 }), nullptr);
		EXPECT_EQ(meshRenderer->getMesh({ meshIndex, 999, 0 }), nullptr);

		auto id = meshRenderer->addMesh(
			meshIndex, ic1, makeMeshInstance({ 1.0f, 2.0f, 3.0f })
		);
		ASSERT_NE(meshRenderer->getMesh(id), nullptr);
		ASSERT_TRUE(meshRenderer->removeMesh(id));
		EXPECT_EQ(meshRenderer->getMesh(id), nullptr);
	}

	TEST_F(MeshRendererTest, invalidMeshIndex) {
		EXPECT_FALSE(meshRenderer->addInstanceCollection(999).has_value());
		EXPECT_FALSE(meshRenderer->getBatchAmount(meshIndex, 999).has_value());
		EXPECT_EQ(meshRenderer->getBatch(999, ic1), nullptr);
		EXPECT_EQ(meshRenderer->getBatch(meshIndex, 999), nullptr);
		EXPECT_EQ(meshRenderer->getBatch(999, 999), nullptr);
		EXPECT_FALSE(meshRenderer->removeMesh({ 999, 0, 0 }));
		EXPECT_THROW(
			meshRenderer->addMesh(999, ic1, makeMeshInstance()),
			std::out_of_range
		);
		EXPECT_THROW(
			meshRenderer->addMesh(meshIndex, 999, makeMeshInstance()),
			std::out_of_range
		);
	}

	TEST_F(MeshRendererTest, emptyBatchForNewCollection) {
		auto collectionOpt = meshRenderer->addInstanceCollection(meshIndex);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		ASSERT_EQ(meshRenderer->getBatchAmount(meshIndex, collection).value(), 0);
		auto batch = meshRenderer->getBatch(meshIndex, collection);
		ASSERT_NE(batch, nullptr);
		EXPECT_TRUE(batch->instances.empty());

		auto id = meshRenderer->addMesh(meshIndex, collection, makeMeshInstance());
		EXPECT_EQ(id.collectionIndex, collection);
		EXPECT_EQ(meshRenderer->getBatchAmount(meshIndex, collection).value(), 1);
		EXPECT_EQ(batch->instances.at(0), makeMeshInstance());
	}

	TEST_F(MeshRendererTest, updateInstanceBuffersAfterAddingMeshes) {
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(meshRenderer->updateInstanceBuffers(frame));
		}

		meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance({ 1.0f, 0.0f, 0.0f }));
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(meshRenderer->updateInstanceBuffers(frame));
		}

		// A second update after the dirty flags are cleared is a no-op.
		for (uint32_t frame = 0; frame < VkContext::MAX_FRAMES_IN_FLIGHT; ++frame) {
			EXPECT_NO_THROW(meshRenderer->updateInstanceBuffers(frame));
		}
	}

	TEST_F(MeshRendererTest, reinitializePreservesMeshesAndCollections) {
		auto id = meshRenderer->addMesh(
			meshIndex, ic1, makeMeshInstance({ 1.0f, 2.0f, 3.0f })
		);
		EXPECT_NO_THROW(meshRenderer->reinitialize());

		EXPECT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 1);
		ASSERT_NE(meshRenderer->getMesh(id), nullptr);
		EXPECT_EQ(
			*meshRenderer->getMesh(id),
			makeMeshInstance({ 1.0f, 2.0f, 3.0f })
		);

		meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance({ 4.0f, 0.0f, 0.0f }));
		EXPECT_EQ(meshRenderer->getBatchAmount(meshIndex, ic1).value(), 2);
		EXPECT_NO_THROW(meshRenderer->updateInstanceBuffers(0));
	}

	TEST_F(MeshRendererTest, drawRecordsMeshes) {
		meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance({ 1.0f, 0.0f, 0.0f }));
		meshRenderer->updateInstanceBuffers(0);

		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				meshRenderer->draw(commandBuffer, frame);
			}
		);
	}

	TEST_F(MeshRendererTest, drawWithNoMeshesIsNoOp) {
		auto local = std::make_unique<MeshRenderer>(ctxt, renderPassManager);
		EXPECT_NO_THROW(local->draw(VK_NULL_HANDLE, 0));
		local->cleanup();
	}

	TEST_F(MeshRendererTest, cleanupClearsMeshes) {
		meshRenderer->addMesh(meshIndex, ic1, makeMeshInstance());
		EXPECT_NO_THROW(meshRenderer->cleanup());

		EXPECT_FALSE(meshRenderer->getBatchAmount(meshIndex, ic1).has_value());
		EXPECT_EQ(meshRenderer->getBatch(meshIndex, ic1), nullptr);
		EXPECT_FALSE(meshRenderer->addInstanceCollection(meshIndex).has_value());
		EXPECT_EQ(meshRenderer->getMesh({ meshIndex, ic1, 0 }), nullptr);
		EXPECT_FALSE(meshRenderer->removeMesh({ meshIndex, ic1, 0 }));

		// Cleanup is idempotent; TearDown calls it again.
		EXPECT_NO_THROW(meshRenderer->cleanup());
	}

	TEST_F(MeshRendererTest, loadAndUseMeshBeforeInitialize) {
		auto local = std::make_unique<MeshRenderer>(ctxt, renderPassManager);

		uint32_t localMesh = local->loadMesh(
			makeTriangleVertices(),
			makeTriangleIndices()
		);
		EXPECT_EQ(localMesh, 0);

		auto collectionOpt = local->addInstanceCollection(localMesh);
		ASSERT_TRUE(collectionOpt.has_value());
		uint32_t collection = *collectionOpt;

		auto id = local->addMesh(localMesh, collection, makeMeshInstance());
		EXPECT_EQ(id.meshIndex, localMesh);
		EXPECT_EQ(id.collectionIndex, collection);

		local->initialize(meshUniformBuffers);
		EXPECT_EQ(local->getBatchAmount(localMesh, collection).value(), 1);
		EXPECT_NO_THROW(local->updateInstanceBuffers(0));

		recordInRenderPass(
			[&](VkCommandBuffer commandBuffer, uint32_t frame) {
				local->draw(commandBuffer, frame);
			}
		);

		local->cleanup();
	}
}
