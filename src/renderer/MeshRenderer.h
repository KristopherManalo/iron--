#pragma once
#define GLFW_INCLUDE_VULKAN

#include "Vulkan/VkContext.h"
#include "RenderPassManager.h"

#include "resources/Buffer.h"
#include "types/MeshVertex.h"
#include "types/MeshInstance.h"

#include <memory>
#include <vector>
#include <string>
#include <vulkan/vulkan_core.h>
#include <cstdint>
#include <array>
#include <optional>
#include <span>

/// @brief Subrenderer that draws 3D meshes, instanced by
/// model matrix + tint. Mirrors SpriteRenderer, but with
/// per-mesh vertex/index buffers and a single CameraUBO
/// descriptor set (binding 0) fed by a Camera3d.
class MeshRenderer {
public:
	/// @brief Constructs mesh rendering.
	/// @param ctxt Vulkan context.
	/// @param rpm Render pass manager.
	MeshRenderer(
		VkContext& ctxt,
		RenderPassManager& rpm
	);

	/// @brief Initializes pipelines, descriptor sets and
	/// per-frame instance buffers for meshes loaded so far.
	/// @param meshUniformBuffers Per-frame CameraUBO buffers
	/// (owned by Renderer, written from Camera3d).
	void initialize(
		std::array<std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT>&
			meshUniformBuffers
	);

	/// @brief Reinitializes pipeline resources.
	void reinitialize();

	/// @brief Cleans any class variables.
	void cleanup();

	/// @brief Puts commands to draw every mesh collection
	/// into the command buffer.
	/// @param commandBuffer Buffer to put commands.
	/// @param currentFrame Frame to draw to.
	void draw(
		VkCommandBuffer commandBuffer,
		uint32_t currentFrame
	);

	/// @brief Updates the instance buffers for the current frame.
	/// @param currentFrame The index of the current frame.
	void updateInstanceBuffers(
		uint32_t currentFrame
	);

	/// @brief Loads a mesh and returns its index.
	/// Creates vertex/index buffers immediately.
	/// @param vertices Mesh vertices.
	/// @param indices Triangle indices.
	/// @param maxInstances Maximum instances per collection.
	/// @return Mesh index.
	uint32_t loadMesh(
		const std::vector<MeshVertex>& vertices,
		const std::vector<uint32_t>& indices,
		uint32_t maxInstances = 256
	);

	/// @brief Creates a new instance collection for a mesh.
	/// @param meshIndex Index referring to mesh.
	/// @return Optional containing collection index, nullopt if
	/// the mesh index is invalid.
	std::optional<uint32_t> addInstanceCollection(
		uint32_t meshIndex
	);

	/// @brief Adds an instance to a mesh collection.
	/// @param meshIndex Index of mesh.
	/// @param collectionIndex Index of collection.
	/// @param instance Instance data.
	/// @return MeshID identifying the instance.
	MeshID addMesh(
		uint32_t meshIndex,
		uint32_t collectionIndex,
		const MeshInstance& instance
	);

	/// @brief Removes an instance by MeshID.
	/// @param id MeshID of instance to remove.
	/// @return True if success, else false.
	bool removeMesh(
		MeshID id
	);

	/// @brief Gets a modifiable MeshInstance by MeshID.
	/// @param id MeshID of instance to get.
	/// @return Pointer to MeshInstance, or nullptr if not found.
	MeshInstance* getMesh(MeshID id);

	/// @brief Gets amount of instances in a collection.
	/// @param meshIndex Index of mesh.
	/// @param collectionIndex Index of collection.
	/// @return Amount in batch, or nullopt if invalid.
	std::optional<uint32_t> getBatchAmount(
		uint32_t meshIndex,
		uint32_t collectionIndex
	) const;

	/// @brief Gets a modifiable pointer to all MeshInstances
	/// of a mesh/collection pair.
	/// @param meshIndex Index of mesh.
	/// @param collectionIndex Index of collection.
	/// @return Pointer to instances, or nullptr if invalid.
	MeshInstances* const getBatch(
		uint32_t meshIndex,
		uint32_t collectionIndex
	);

private:
	struct MeshData {
		std::vector<MeshVertex> vertices;
		std::vector<uint32_t> indices;
		uint32_t maxInstances = 0;
		uint32_t indexCount = 0;
		uint32_t nextInstanceID = 0;
		std::unique_ptr<Buffer> vertexBuffer;
		std::unique_ptr<Buffer> indexBuffer;
		std::vector<MeshInstances> collections;
	};

	VkContext& ctxt;
	RenderPassManager& rpm;

	bool inited = false;

	VkPipeline graphicsPipeline = VK_NULL_HANDLE;
	VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
	VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	std::array<VkDescriptorSet, VkContext::MAX_FRAMES_IN_FLIGHT>
		descriptorSets{};

	std::vector<MeshData> meshes;

	using FrameBuffers
		= std::array<
			std::unique_ptr<Buffer>,
			VkContext::MAX_FRAMES_IN_FLIGHT
		>;
	std::vector<std::vector<FrameBuffers>> instanceBuffers;
	using FrameDirtyFlags
		= std::array<bool, VkContext::MAX_FRAMES_IN_FLIGHT>;
	std::vector<std::vector<FrameDirtyFlags>> dirty;

	std::span<std::unique_ptr<Buffer>> meshUniformBuffersSpan;

	void initializePipeline();
	void cleanupPipeline();

	void createPipelineLayout();
	void createGraphicsPipeline();
	void createDescriptorSetLayout();
	void createDescriptorPool();
	void createDescriptorSets();

	void createInstanceBuffers();
	void createInstanceBuffers(uint32_t meshIndex);

	void createVertexBuffer(
		MeshData& mesh,
		const std::vector<MeshVertex>& vertices
	);
	void createIndexBuffer(
		MeshData& mesh,
		const std::vector<uint32_t>& indices
	);

	/// @brief Finds an instance location by id.
	std::optional<uint32_t> getInstanceLocation(
		uint32_t meshIndex,
		uint32_t collectionIndex,
		uint32_t instanceID
	) const;
};
