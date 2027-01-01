#include <memory>
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <array>
#include <optional>
#include <cstdint>
#include <utility>

#include "MeshRenderer.h"
#include "renderer/FileHelper.h"

#include "types/CameraUBO.h"
#include "RenderPassManager.h"
#include <Vulkan/VkContext.h>
#include <resources/Buffer.h>
#include <vulkan/vulkan_core.h>

MeshRenderer::MeshRenderer(
	VkContext& ctxt,
	RenderPassManager& rpm
) : ctxt(ctxt), rpm(rpm) {
}

void MeshRenderer::initialize(
	std::array<std::unique_ptr<Buffer>,
		VkContext::MAX_FRAMES_IN_FLIGHT>& meshUniformBuffers
) {
	meshUniformBuffersSpan = meshUniformBuffers;
	initializePipeline();
	inited = true;
}

void MeshRenderer::initializePipeline() {
	createInstanceBuffers();
	createDescriptorSetLayout();
	createPipelineLayout();
	createGraphicsPipeline();
	createDescriptorPool();
	createDescriptorSets();
}

void MeshRenderer::reinitialize() {
	cleanupPipeline();
	initializePipeline();
}

void MeshRenderer::cleanupPipeline() {
	VkDevice device = ctxt.getDevice();

	if (graphicsPipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(device, graphicsPipeline, nullptr);
		graphicsPipeline = VK_NULL_HANDLE;
	}
	if (pipelineLayout != VK_NULL_HANDLE) {
		vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
		pipelineLayout = VK_NULL_HANDLE;
	}
	if (descriptorPool != VK_NULL_HANDLE) {
		vkDestroyDescriptorPool(device, descriptorPool, nullptr);
		descriptorPool = VK_NULL_HANDLE;
	}
	descriptorSets.fill(VK_NULL_HANDLE);
	if (descriptorSetLayout != VK_NULL_HANDLE) {
		vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
		descriptorSetLayout = VK_NULL_HANDLE;
	}
	instanceBuffers.clear();
}

void MeshRenderer::cleanup() {
	cleanupPipeline();
	// MeshData buffers are destroyed with the vector.
	meshes.clear();
	dirty.clear();
}

void MeshRenderer::draw(
	VkCommandBuffer commandBuffer,
	uint32_t currentFrame
) {
	if (meshes.empty()) {
		return;
	}

	vkCmdBindPipeline(
		commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		graphicsPipeline
	);

	VkDescriptorSet descriptorSet = descriptorSets[currentFrame];
	vkCmdBindDescriptorSets(
		commandBuffer,
		VK_PIPELINE_BIND_POINT_GRAPHICS,
		pipelineLayout,
		0,
		1,
		&descriptorSet,
		0,
		nullptr
	);

	for (size_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex) {
		const MeshData& mesh = meshes[meshIndex];
		for (size_t collectionIndex = 0;
			collectionIndex < mesh.collections.size();
			++collectionIndex) {
			const MeshInstances& batch = mesh.collections[collectionIndex];
			if (batch.instances.empty()) {
				continue;
			}

			VkBuffer vertexBuffers[] = {
				mesh.vertexBuffer->get(),
				instanceBuffers[meshIndex][collectionIndex][currentFrame]->get()
			};
			VkDeviceSize offsets[] = { 0, 0 };

			vkCmdBindVertexBuffers(
				commandBuffer,
				0,
				2,
				vertexBuffers,
				offsets
			);

			vkCmdBindIndexBuffer(
				commandBuffer,
				mesh.indexBuffer->get(),
				0,
				VK_INDEX_TYPE_UINT32
			);

			vkCmdDrawIndexed(
				commandBuffer,
				mesh.indexCount,
				static_cast<uint32_t>(batch.instances.size()),
				0,
				0,
				0
			);
		}
	}
}

void MeshRenderer::updateInstanceBuffers(uint32_t currentFrame) {
	for (size_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex) {
		for (size_t collectionIndex = 0;
			collectionIndex < meshes[meshIndex].collections.size();
			++collectionIndex) {
			if (!dirty[meshIndex][collectionIndex][currentFrame]) {
				continue;
			}
			const MeshInstances& batch =
				meshes[meshIndex].collections[collectionIndex];
			if (batch.instances.empty()) {
				dirty[meshIndex][collectionIndex][currentFrame] = false;
				continue;
			}
			instanceBuffers[meshIndex][collectionIndex][currentFrame]->write(
				batch.instances.data(),
				batch.instances.size() * sizeof(MeshInstance),
				0
			);
			dirty[meshIndex][collectionIndex][currentFrame] = false;
		}
	}
}

uint32_t MeshRenderer::loadMesh(
	const std::vector<MeshVertex>& vertices,
	const std::vector<uint32_t>& indices,
	uint32_t maxInstances
) {
	if (vertices.empty()) {
		throw std::invalid_argument("Mesh requires at least one vertex");
	}
	if (indices.empty()) {
		throw std::invalid_argument("Mesh requires at least one index");
	}

	MeshData mesh;
	mesh.vertices = vertices;
	mesh.indices = indices;
	mesh.maxInstances = maxInstances;
	mesh.indexCount = static_cast<uint32_t>(indices.size());

	createVertexBuffer(mesh, vertices);
	createIndexBuffer(mesh, indices);

	meshes.push_back(std::move(mesh));
	dirty.push_back(std::vector<FrameDirtyFlags>());
	instanceBuffers.push_back(std::vector<FrameBuffers>());

	return static_cast<uint32_t>(meshes.size() - 1);
}

std::optional<uint32_t> MeshRenderer::addInstanceCollection(
	uint32_t meshIndex
) {
	if (meshIndex >= meshes.size()) {
		return std::nullopt;
	}

	meshes[meshIndex].collections.push_back(MeshInstances{});

	FrameDirtyFlags frameDirty{};
	frameDirty.fill(true);
	dirty[meshIndex].push_back(frameDirty);
	instanceBuffers[meshIndex].push_back(FrameBuffers{});

	if (inited) {
		createInstanceBuffers(meshIndex);
	}

	return static_cast<uint32_t>(
		meshes[meshIndex].collections.size() - 1
	);
}

MeshID MeshRenderer::addMesh(
	uint32_t meshIndex,
	uint32_t collectionIndex,
	const MeshInstance& instance
) {
	if (meshIndex >= meshes.size()) {
		throw std::out_of_range("Invalid mesh index");
	}
	if (collectionIndex >= meshes[meshIndex].collections.size()) {
		throw std::out_of_range("Invalid collection index");
	}
	MeshData& mesh = meshes[meshIndex];
	if (mesh.collections[collectionIndex].instances.size()
		>= mesh.maxInstances) {
		throw std::length_error("Mesh instance capacity exceeded");
	}

	uint32_t instanceID = mesh.nextInstanceID++;
	uint32_t location = static_cast<uint32_t>(
		mesh.collections[collectionIndex].instances.size()
	);
	mesh.collections[collectionIndex].instances.push_back(instance);
	mesh.collections[collectionIndex].locations.emplace(instanceID, location);
	mesh.collections[collectionIndex].locationToId.emplace(
		location, instanceID
	);

	dirty[meshIndex][collectionIndex].fill(true);

	return MeshID{ meshIndex, collectionIndex, instanceID };
}

bool MeshRenderer::removeMesh(MeshID id) {
	if (id.meshIndex >= meshes.size()) {
		return false;
	}
	if (id.collectionIndex >=
		meshes[id.meshIndex].collections.size()) {
		return false;
	}

	std::optional<uint32_t> location = getInstanceLocation(
		id.meshIndex, id.collectionIndex, id.instanceID
	);
	if (!location.has_value()) {
		return false;
	}

	MeshInstances& collection =
		meshes[id.meshIndex].collections[id.collectionIndex];
	uint32_t lastIndex = static_cast<uint32_t>(
		collection.instances.size() - 1
	);

	if (*location != lastIndex) {
		auto movedIt = collection.locationToId.find(lastIndex);
		if (movedIt == collection.locationToId.end()) {
			return false;
		}
		uint32_t movedID = movedIt->second;
		collection.instances[*location] =
			std::move(collection.instances[lastIndex]);
		collection.locations[movedID] = *location;
		collection.locationToId[*location] = movedID;
		collection.locationToId.erase(lastIndex);
	} else {
		collection.locationToId.erase(*location);
	}

	collection.instances.pop_back();
	collection.locations.erase(id.instanceID);

	dirty[id.meshIndex][id.collectionIndex].fill(true);
	return true;
}

MeshInstance* MeshRenderer::getMesh(MeshID id) {
	std::optional<uint32_t> location = getInstanceLocation(
		id.meshIndex, id.collectionIndex, id.instanceID
	);
	if (!location.has_value()) {
		return nullptr;
	}
	dirty[id.meshIndex][id.collectionIndex].fill(true);
	return &meshes[id.meshIndex]
		.collections[id.collectionIndex]
		.instances.at(*location);
}

std::optional<uint32_t> MeshRenderer::getBatchAmount(
	uint32_t meshIndex,
	uint32_t collectionIndex
) const {
	if (meshIndex >= meshes.size()) {
		return std::nullopt;
	}
	if (collectionIndex >= meshes[meshIndex].collections.size()) {
		return std::nullopt;
	}
	return static_cast<uint32_t>(
		meshes[meshIndex].collections[collectionIndex].instances.size()
	);
}

MeshInstances* const MeshRenderer::getBatch(
	uint32_t meshIndex,
	uint32_t collectionIndex
) {
	if (meshIndex >= meshes.size()) {
		return nullptr;
	}
	if (collectionIndex >= meshes[meshIndex].collections.size()) {
		return nullptr;
	}
	return &meshes[meshIndex].collections[collectionIndex];
}

std::optional<uint32_t> MeshRenderer::getInstanceLocation(
	uint32_t meshIndex,
	uint32_t collectionIndex,
	uint32_t instanceID
) const {
	if (meshIndex >= meshes.size()) {
		return std::nullopt;
	}
	if (collectionIndex >= meshes[meshIndex].collections.size()) {
		return std::nullopt;
	}
	auto it = meshes[meshIndex].collections[collectionIndex]
		.locations.find(instanceID);
	if (it == meshes[meshIndex].collections[collectionIndex]
			.locations.end()) {
		return std::nullopt;
	}
	return it->second;
}

void MeshRenderer::createPipelineLayout() {
	VkPipelineLayoutCreateInfo pipelineLayoutInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
		.setLayoutCount = 1,
		.pSetLayouts = &descriptorSetLayout,
	};
	if (vkCreatePipelineLayout(
		ctxt.getDevice(),
		&pipelineLayoutInfo,
		nullptr,
		&pipelineLayout
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create mesh pipeline layout");
	}
}

void MeshRenderer::createGraphicsPipeline() {
	auto vertShaderCode = readFile("shaders/mesh.vert.spv");
	auto fragShaderCode = readFile("shaders/mesh.frag.spv");

	VkShaderModule vertShaderModule
		= createShaderModule(ctxt, vertShaderCode);
	VkShaderModule fragShaderModule
		= createShaderModule(ctxt, fragShaderCode);

	VkPipelineShaderStageCreateInfo vertShaderStageInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_VERTEX_BIT,
		.module = vertShaderModule,
		.pName = "main"
	};
	VkPipelineShaderStageCreateInfo fragShaderStageInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
		.stage = VK_SHADER_STAGE_FRAGMENT_BIT,
		.module = fragShaderModule,
		.pName = "main"
	};
	VkPipelineShaderStageCreateInfo shaderStages[] = {
		vertShaderStageInfo,
		fragShaderStageInfo
	};

	std::vector<VkDynamicState> dynamicStates = {
		VK_DYNAMIC_STATE_VIEWPORT,
		VK_DYNAMIC_STATE_SCISSOR,
	};

	std::array<VkVertexInputBindingDescription, 2> bindingDescriptions = {
		MeshVertex::getBindingDescription(),
		MeshInstance::getBindingDescription()
	};

	std::array<VkVertexInputAttributeDescription,
		MeshVertex::ATTRIBUTE_COUNT + MeshInstance::ATTRIBUTE_COUNT>
		attributeDescriptions{};

	auto vertexAttributes = MeshVertex::getAttributeDescriptions();
	auto instanceAttributes = MeshInstance::getAttributeDescriptions();

	std::copy(
		vertexAttributes.begin(),
		vertexAttributes.end(),
		attributeDescriptions.begin()
	);
	std::copy(
		instanceAttributes.begin(),
		instanceAttributes.end(),
		attributeDescriptions.begin() + vertexAttributes.size()
	);

	VkPipelineVertexInputStateCreateInfo vertexInputInfo{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
		.vertexBindingDescriptionCount =
			static_cast<uint32_t>(bindingDescriptions.size()),
		.pVertexBindingDescriptions = bindingDescriptions.data(),
		.vertexAttributeDescriptionCount =
			static_cast<uint32_t>(attributeDescriptions.size()),
		.pVertexAttributeDescriptions = attributeDescriptions.data(),
	};

	VkPipelineInputAssemblyStateCreateInfo inputAssembly{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
		.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
		.primitiveRestartEnable = VK_FALSE,
	};

	VkPipelineViewportStateCreateInfo viewportState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
		.viewportCount = 1,
		.scissorCount = 1,
	};

	VkPipelineRasterizationStateCreateInfo rasterizer{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = VK_POLYGON_MODE_FILL,
		.cullMode = VK_CULL_MODE_BACK_BIT,
		// Outward-wound triangles appear clockwise in Vulkan's
		// y-down framebuffer space, matching SpriteRenderer.
		.frontFace = VK_FRONT_FACE_CLOCKWISE,
		.depthBiasEnable = VK_FALSE,
		.depthBiasConstantFactor = 0.0f,
		.depthBiasClamp = 0.0f,
		.depthBiasSlopeFactor = 0.0f,
		.lineWidth = 1.0f,
	};

	VkPipelineMultisampleStateCreateInfo multisampling{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
		.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
		.sampleShadingEnable = VK_FALSE,
	};

	VkPipelineDepthStencilStateCreateInfo depthStencil{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		.depthTestEnable = VK_TRUE,
		.depthWriteEnable = VK_TRUE,
		.depthCompareOp = VK_COMPARE_OP_LESS,
		.depthBoundsTestEnable = VK_FALSE,
		.front = {},
		.back = {},
		.minDepthBounds = 0.0f,
		.maxDepthBounds = 1.0f,
	};

	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_FALSE,
		.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
		.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
		.colorBlendOp = VK_BLEND_OP_ADD,
		.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
		.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO,
		.alphaBlendOp = VK_BLEND_OP_ADD,
		.colorWriteMask = VK_COLOR_COMPONENT_R_BIT
			| VK_COLOR_COMPONENT_G_BIT
			| VK_COLOR_COMPONENT_B_BIT
			| VK_COLOR_COMPONENT_A_BIT,
	};

	VkPipelineColorBlendStateCreateInfo colorBlending{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
		.logicOpEnable = VK_FALSE,
		.logicOp = VK_LOGIC_OP_COPY,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment,
		.blendConstants = { 1.0f, 1.0f, 1.0f, 1.0f },
	};

	VkPipelineDynamicStateCreateInfo dynamicState{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
		.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
		.pDynamicStates = dynamicStates.data()
	};

	VkGraphicsPipelineCreateInfo pipelineInfo{
		.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
		.stageCount = 2,
		.pStages = shaderStages,
		.pVertexInputState = &vertexInputInfo,
		.pInputAssemblyState = &inputAssembly,
		.pViewportState = &viewportState,
		.pRasterizationState = &rasterizer,
		.pMultisampleState = &multisampling,
		.pDepthStencilState = &depthStencil,
		.pColorBlendState = &colorBlending,
		.pDynamicState = &dynamicState,
		.layout = pipelineLayout,
		.renderPass = rpm.getMainRenderPass(),
		.subpass = 0,
		.basePipelineHandle = VK_NULL_HANDLE,
		.basePipelineIndex = -1,
	};

	if (vkCreateGraphicsPipelines(
		ctxt.getDevice(),
		VK_NULL_HANDLE,
		1,
		&pipelineInfo,
		nullptr,
		&graphicsPipeline
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create mesh graphics pipeline");
	}

	vkDestroyShaderModule(ctxt.getDevice(), fragShaderModule, nullptr);
	vkDestroyShaderModule(ctxt.getDevice(), vertShaderModule, nullptr);
}

void MeshRenderer::createDescriptorSetLayout() {
	VkDescriptorSetLayoutBinding cameraUBO{
		.binding = 0,
		.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT
	};

	VkDescriptorSetLayoutCreateInfo layoutInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = 1,
		.pBindings = &cameraUBO,
	};

	if (vkCreateDescriptorSetLayout(
		ctxt.getDevice(),
		&layoutInfo,
		nullptr,
		&descriptorSetLayout
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create mesh descriptor set layout");
	}
}

void MeshRenderer::createDescriptorPool() {
	VkDescriptorPoolSize poolSize{
		.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		.descriptorCount = VkContext::MAX_FRAMES_IN_FLIGHT,
	};

	VkDescriptorPoolCreateInfo poolInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.maxSets = VkContext::MAX_FRAMES_IN_FLIGHT,
		.poolSizeCount = 1,
		.pPoolSizes = &poolSize,
	};

	if (vkCreateDescriptorPool(
		ctxt.getDevice(),
		&poolInfo,
		nullptr,
		&descriptorPool
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create mesh descriptor pool");
	}
}

void MeshRenderer::createDescriptorSets() {
	std::vector<VkDescriptorSetLayout> layouts(
		VkContext::MAX_FRAMES_IN_FLIGHT,
		descriptorSetLayout
	);
	std::vector<VkDescriptorSet> allocatedSets(layouts.size());

	VkDescriptorSetAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = descriptorPool,
		.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
		.pSetLayouts = layouts.data()
	};

	if (vkAllocateDescriptorSets(
		ctxt.getDevice(),
		&allocInfo,
		allocatedSets.data()
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate mesh descriptor sets");
	}

	for (size_t frame = 0;
		frame < VkContext::MAX_FRAMES_IN_FLIGHT;
		++frame) {
		descriptorSets[frame] = allocatedSets[frame];

		VkDescriptorBufferInfo cameraInfo{
			.buffer = meshUniformBuffersSpan[frame]->get(),
			.offset = 0,
			.range = sizeof(CameraUBO)
		};

		VkWriteDescriptorSet write{
			.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
			.dstSet = descriptorSets[frame],
			.dstBinding = 0,
			.descriptorCount = 1,
			.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.pBufferInfo = &cameraInfo,
		};

		vkUpdateDescriptorSets(
			ctxt.getDevice(),
			1,
			&write,
			0,
			nullptr
		);
	}
}

void MeshRenderer::createInstanceBuffers() {
	instanceBuffers.resize(meshes.size());
	dirty.resize(meshes.size());
	for (size_t meshIndex = 0; meshIndex < meshes.size(); ++meshIndex) {
		dirty[meshIndex].resize(
			meshes[meshIndex].collections.size()
		);
		for (auto& frameDirty : dirty[meshIndex]) {
			frameDirty.fill(false);
		}
		instanceBuffers[meshIndex].resize(
			meshes[meshIndex].collections.size()
		);
		for (size_t collectionIndex = 0;
			collectionIndex < meshes[meshIndex].collections.size();
			++collectionIndex) {
			for (size_t frame = 0;
				frame < VkContext::MAX_FRAMES_IN_FLIGHT;
				++frame) {
				instanceBuffers[meshIndex][collectionIndex][frame] =
					std::make_unique<Buffer>(
						ctxt,
						meshes[meshIndex].maxInstances
							* sizeof(MeshInstance),
						VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
						VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
							| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
					);
			}
		}
	}
}

void MeshRenderer::createInstanceBuffers(uint32_t meshIndex) {
	auto& meshBuffers = instanceBuffers[meshIndex];
	// addInstanceCollection already pushed a FrameBuffers slot;
	// fill its per-frame buffers.
	auto& frameBuffers = meshBuffers.back();
	for (size_t frame = 0;
		frame < VkContext::MAX_FRAMES_IN_FLIGHT;
		++frame) {
		frameBuffers[frame] = std::make_unique<Buffer>(
			ctxt,
			meshes[meshIndex].maxInstances * sizeof(MeshInstance),
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
	}
}

void MeshRenderer::createVertexBuffer(
	MeshData& mesh,
	const std::vector<MeshVertex>& vertices
) {
	VkDeviceSize bufferSize =
		sizeof(MeshVertex) * vertices.size();

	mesh.vertexBuffer = std::make_unique<Buffer>(
		ctxt,
		bufferSize,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
			| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);
	mesh.vertexBuffer->write(vertices.data(), bufferSize, 0);
}

void MeshRenderer::createIndexBuffer(
	MeshData& mesh,
	const std::vector<uint32_t>& indices
) {
	VkDeviceSize bufferSize =
		sizeof(uint32_t) * indices.size();

	mesh.indexBuffer = std::make_unique<Buffer>(
		ctxt,
		bufferSize,
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
			| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);
	mesh.indexBuffer->write(indices.data(), bufferSize, 0);
}
