#pragma once
#define GLFW_INCLUDE_VULKAN

#include "Vulkan/VkContext.h"
#include "RenderPassManager.h"

#include "resources/Buffer.h"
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
#include <span>
#include <types/SceneSheet.h>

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
		std::array<std::unique_ptr<Buffer>, 
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			worldUniformBuffers,
		std::array<std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			screenUniformBuffers,
		std::array<std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			world3dUniformBuffers
	);

	/// @brief Reinitializes resources.
	///
	/// Should not have to be called, but is
	/// still public method.
	void reinitialize();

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
		std::span<const SceneSheet> toDraw 
	);

	/// @brief 
	/// @param commandBuffer 
	/// @param currentFrame 
	/// @param sheetIndex 
	void drawScreenSpace(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame,
		std::span<const SceneSheet> toDraw
	);

	/// @brief Puts commands to draw World3d (billboard) sprites
	/// into command buffer. Throws if a collection's space is
	/// not RenderSpace::World3d.
	/// @param commandBuffer Buffer to put commands.
	/// @param currentFrame Frame to draw to.
	/// @param toDraw Span of sheet indices to draw.
	void drawWorld3d(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame,
		std::span<const SceneSheet> toDraw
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
		//RenderSpace space,
		uint32_t maxInstances = 252
	);

	/// @brief Create a new container of instances
	/// @param sheetIndex Index referring to sprite sheet.
	/// @param space Target space to render to.
	/// @return Optional containing instanceIndex, 
	/// nullopt if failed.
	const std::optional<uint32_t> addInstanceCollection(
		const uint32_t sheetIndex,
		RenderSpace space = RenderSpace::World
	);

	/// @brief Adds sprite to sprite sheet's instance.
	/// @param sheetIndex Index of sprite sheet.
	/// @param instance Instance info of new sprite.
	/// @return {sheetIndex, spriteLocation}
	SpriteID addSprite(
		uint32_t sheetIndex,
		uint32_t instancesIndex,
		const SpriteInstance& instance
	);

	/// @brief Removes sprite by SpriteID.
	/// @param id SpriteID of sprite to remove.
	/// @return True if success, else false.
	bool removeSprite(
		SpriteID id
	);

	/// @brief Gets a modifiable SpriteInstance
	/// by SpriteID.
	/// @param id SpriteID of sprite to get.
	/// @return Pointer to SpriteInstance.
	SpriteInstance* getSprite(SpriteID id);

	/// @brief Gets amount of sprites in 
	/// a collection of a sprite sheet.
	/// @param sheetIndex SheetIndex of sprite sheet.
	/// @param instanceIndex Index of collection.
	/// @return Amount in batch.
	std::optional<uint32_t> getBatchAmount(
		uint32_t sheetIndex,
		uint32_t instanceIndex
	) const;

	/// @brief Gets a modifiable pointer
	/// to all SpriteInstances of a sheet, 
	/// instance pair.
	/// @param sheetIndex Index of sprite sheet.
	/// @param instanceIndex Index of instance collection
	/// @return A pointer to instances.
	SpriteInstances* const getBatch(
		uint32_t sheetIndex,
		uint32_t instanceIndex
	);

private:
	
	VkContext& ctxt;
	RenderPassManager& rpm;

	bool inited = false;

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
	VkPipeline world3dPipeline = VK_NULL_HANDLE;

	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	// One descriptor pool per sheet: adding a sheet only allocates
	// from a fresh pool, leaving existing sheets' sets untouched.
	std::vector<VkDescriptorPool> descriptorPools;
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
	//std::vector<std::array<
	//	std::unique_ptr<Buffer>,
	//	VkContext::MAX_FRAMES_IN_FLIGHT
	//>> instanceBuffers;
	using FrameBuffers
		= std::array<
            std::unique_ptr<Buffer>,
            VkContext::MAX_FRAMES_IN_FLIGHT
		>;
	std::vector<std::vector<FrameBuffers>> instanceBuffers;
	uint32_t instanceCount = 0;
	using FrameDirtyFlags
		= std::array<
            bool, 
            VkContext::MAX_FRAMES_IN_FLIGHT
        >;
	//std::vector<
	//	std::array<bool, VkContext::MAX_FRAMES_IN_FLIGHT
	//>> dirty;
	std::vector<std::vector<FrameDirtyFlags>> dirty;

	std::vector<std::array<
		VkDescriptorSet,
		VkContext::MAX_FRAMES_IN_FLIGHT
	>> screenSpaceDescriptorSets;

	std::vector<std::array<
		VkDescriptorSet,
		VkContext::MAX_FRAMES_IN_FLIGHT
	>> world3dDescriptorSets;

	std::vector<std::unique_ptr<SpriteSheet>> spriteSheets;

	std::span<std::unique_ptr<Buffer>> wub;
	std::span<std::unique_ptr<Buffer>> sub;
	std::span<std::unique_ptr<Buffer>> w3ub;

	void createPipelineLayout();
	void createGraphicsPipeline();

	void createDescriptorSetLayout();
	// One pool per sheet, so a new sheet gets its own pool instead of
	// forcing every existing sheet's descriptor sets to be reallocated.
	void createDescriptorPoolForSheet();
	void createDescriptorSetsForSheet(uint32_t sheetIndex);

	void createScreenSpacePipeline();

	void createScreenSpaceDescriptorSetsForSheet(uint32_t sheetIndex);

	void createWorld3dPipeline();

	void createWorld3dDescriptorSetsForSheet(uint32_t sheetIndex);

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
	void createInstanceBuffers(uint32_t sheetIndex);

	void initializePipeline();
	void cleanupPipeline();
};

