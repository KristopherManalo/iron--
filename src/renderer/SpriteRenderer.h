#pragma once
#define GLFW_INCLUDE_VULKAN

#include "Vulkan/VkContext.h"
#include "RenderPassManager.h"

#include "resources/Buffer.h"
#include "resources/Texture.h"
#include "types/Vertex.h"
#include "types/SpriteInstance.h"
#include "types/SpriteSheet.h"
#include "types/SpriteUV.h"

#include <memory>
#include <vector>
#include <string>
#include <vulkan/vulkan_core.h>
#include <cstdint>
#include <array>
#include <optional>
#include <utility>
#include <span>

/// @brief Subrenderer that
/// allows 2d images to be rendered
class SpriteRenderer {
public:
	/// @brief Construsts sprite rendering.
	/// @param ctxt Vulkan context.
	/// @param rpm Render pass manager.
	SpriteRenderer(
		VkContext& ctxt,
		RenderPassManager& rpm
	);

	/// @brief Initializes any necesarry 
	/// class variables
	void initialize(
		const std::array<std::unique_ptr<Buffer>, 
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			worldUniformBuffers,
		const std::array<std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			screenUniformBuffers
	);

	/// @brief Cleans any class variables
	void cleanup();

	/// @brief Puts commands to draw all sprites
	/// into command buffer.
	/// @param commandBuffer Buffer to put commands.
	/// @param currentFrame Frame to draw to.
    /// @depcrecated Preference to draw with index of sheet,
	/// provide sheetIndices.
	void draw(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame
	);

	/// @brief Puts command to draw all inputed spriteIndex
	/// into command buffer.
	/// @param commandBuffer  Buffer to put commands.
	/// @param currentFrame Frame to draw to.
	/// @param sheetIndices Span of sheet indices to draw.
	void draw(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame,
		std::span<const uint32_t> sheetIndices
	);

	/// @brief 
	/// @param commandBuffer 
	/// @param currentFrame 
	/// @param sheetIndex 
	void drawScreenSpace(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame,
		uint32_t sheetIndex
	);

	/// @brief Updates the instance buffers for the current frame.
	/// @param currentFrame The index of the current frame.
	void updateInstanceBuffers(
		uint32_t currentFrame
	);

	/// @brief Loads a sprite sheet into sprite renderer
	/// and returns what index to write instances into.
	/// @param texturePath File path to sprite sheet.
	/// @param sprites UV definitions of sprites.
	/// @param space The space the sprite will render to
	/// @return Sprite sheet index.
	uint32_t loadSpriteSheet(
		const std::string& texturePath,
		const std::vector<SpriteUV>& sprites,
		RenderSpace space,
		uint32_t maxInstances = 252
	);

	/*
	/// @brief Adds an already existing spritesheet.
	/// @param sheet Existing sheet.
	/// @return Sprite sheet index.
	uint32_t addSpriteSheet(
		std::unique_ptr<SpriteSheet> sheet 
	);
	*/

	/// @brief Adds sprite to sprite sheet's instance.
	/// @param sheetIndex Index of sprite sheet.
	/// @param instance Instance info of new sprite.
	/// @return {sheetIndex, spriteLocation}
	SpriteID addSprite(
		uint32_t sheetIndex,
		const SpriteInstance& instance
	);

	bool deleteSprite(
		SpriteID id
	);

	SpriteInstance* getSprite(SpriteID id);

	std::optional<uint32_t> getBatchAmount(
		uint32_t sheetIndex
	) const;

	const std::vector<SpriteInstance>* getBatch(
		uint32_t sheetIndex
	) const;

private:
	
	VkContext& ctxt;
	RenderPassManager& rpm;

	static constexpr std::array<Vertex, 4> vertices{ {
		{ { -0.5f, -0.5f },{ 0.0f, 0.0f } },
		{ { 0.5f, -0.5f },{ 1.0f, 0.0f } },
		{ { 0.5f,  0.5f },{ 1.0f, 1.0f } },
		{ { -0.5f,  0.5f },{ 0.0f, 1.0f } }
	} };

	static constexpr std::array<uint16_t, 6> indices = {
		0, 1, 2,
		2, 3, 0
	};
	static constexpr VkDeviceSize bufferSize = sizeof(indices);

	VkPipeline graphicsPipeline = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkPipeline screenSpacePipeline = VK_NULL_HANDLE;

	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::vector<
		std::array<
		VkDescriptorSet,
		VkContext::MAX_FRAMES_IN_FLIGHT
		>
	> descriptorSets;


	std::unique_ptr<Buffer> vertexBuffer;
	std::unique_ptr<Buffer> indexBuffer;
	uint32_t indexCount = 0;
	std::unique_ptr<Buffer> instanceBuffer;
	std::vector<std::array<
		std::unique_ptr<Buffer>,
		VkContext::MAX_FRAMES_IN_FLIGHT
	>> instanceBuffers;
	uint32_t instanceCount = 0;
	std::vector<
		std::array<bool, VkContext::MAX_FRAMES_IN_FLIGHT
	>> dirty;

	std::vector<std::array<
		VkDescriptorSet,
		VkContext::MAX_FRAMES_IN_FLIGHT
	>> screenSpaceDescriptorSets;

	std::vector<std::unique_ptr<SpriteSheet>> spriteSheets;

	//std::vector<std::vector<SpriteInstance>> instanceBatches;


	void createPipelineLayout();
	void createGraphicsPipeline();

	void createDescriptorSetLayout();
	void createDescriptorPool();
	void createDescriptorSets(
		const std::array<std::unique_ptr<Buffer>, 
			VkContext::MAX_FRAMES_IN_FLIGHT>&
	);

	//void createScreenSpacePipelineLayout();
	void createScreenSpacePipeline();

	//void createScreenSpaceDescriptorSetLayout();
	//void createScreenSpaceDescriptorPool();
	void createScreenSpaceDescriptorSets(
		const std::array<std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT>&
	);

	void copyBuffer(
		VkBuffer srcBuffer,
		VkBuffer dstBuffer,
		VkDeviceSize size
	);

	void createVertexBuffer(
		const std::vector<Vertex>&
	);
	void createIndexBuffer(
		const std::vector<uint16_t>&
	);
	void createVertexBuffer();
	void createIndexBuffer();

	void createInstanceBuffer(
		const std::vector<SpriteInstance>&
	);

	void createInstanceBuffers();

};

