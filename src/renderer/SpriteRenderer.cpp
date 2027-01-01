#include <memory>
#include <stdexcept>
#include <vector>

#include "SpriteRenderer.h"
#include "renderer/FileHelper.h"

#include "types/Vertex.h"
#include "types/SpriteInstance.h"
#include "types/CameraUBO.h"
#include "types/Camera3dUBO.h"
#include <string>
#include <types/SpriteSheet.h>
#include <optional>
#include <cstdint>
#include <Vulkan/VkContext.h>
#include "RenderPassManager.h"
#include <algorithm>
#include <array>
#include <resources/Buffer.h>
#include <vulkan/vulkan_core.h>
#include <utility>
#include <types/SpriteUV.h>
#include <iostream>
#include <span>
#include <types/SceneSheet.h>

SpriteRenderer::SpriteRenderer(
	VkContext& ctxt,
	RenderPassManager& rpm
) : ctxt(ctxt), rpm(rpm) {
}

void SpriteRenderer::initialize(
	std::array<std::unique_ptr<Buffer>, 
		VkContext::MAX_FRAMES_IN_FLIGHT>& 
		worldUniformBuffers,
	std::array<std::unique_ptr<Buffer>, 
		VkContext::MAX_FRAMES_IN_FLIGHT>& 
		screenUniformBuffers,
	std::array<std::unique_ptr<Buffer>,
		VkContext::MAX_FRAMES_IN_FLIGHT>&
		world3dUniformBuffers
) {
	wub = worldUniformBuffers;
	sub = screenUniformBuffers;
	w3ub = world3dUniformBuffers;
	createVertexBuffer();
	createIndexBuffer();

	initializePipeline();

	inited = true;
}

void SpriteRenderer::initializePipeline(
) {
	createInstanceBuffers();

	createDescriptorSetLayout();

	createPipelineLayout();
	createGraphicsPipeline();

	createScreenSpacePipeline();

	createWorld3dPipeline();

	// Descriptor sets are allocated per sheet from a dedicated
	// pool, so loading a sheet later does not disturb these.
	for (size_t sheetIndex = 0;
		sheetIndex < spriteSheets.size();
		++sheetIndex) {
		createDescriptorPoolForSheet();
		createDescriptorSetsForSheet(
			static_cast<uint32_t>(sheetIndex)
		);
		createScreenSpaceDescriptorSetsForSheet(
			static_cast<uint32_t>(sheetIndex)
		);
		createWorld3dDescriptorSetsForSheet(
			static_cast<uint32_t>(sheetIndex)
		);
	}
}

void SpriteRenderer::reinitialize(
) {
	cleanupPipeline();
	initializePipeline();
}

void SpriteRenderer::cleanupPipeline() {
	VkDevice device = ctxt.getDevice();

	// Graphics pipeline resources
	if (graphicsPipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(device, graphicsPipeline, nullptr);
		graphicsPipeline = VK_NULL_HANDLE;
	}

	if (screenSpacePipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(
			ctxt.getDevice(),
			screenSpacePipeline,
			nullptr
		);
		screenSpacePipeline = VK_NULL_HANDLE;
	}

	if (world3dPipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(
			ctxt.getDevice(),
			world3dPipeline,
			nullptr
		);
		world3dPipeline = VK_NULL_HANDLE;
	}

	if (pipelineLayout != VK_NULL_HANDLE) {
		vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
		pipelineLayout = VK_NULL_HANDLE;
	}

	// Descriptor resources: one pool per sheet.
	for (auto pool : descriptorPools) {
		if (pool != VK_NULL_HANDLE) {
			vkDestroyDescriptorPool(device, pool, nullptr);
		}
	}
	descriptorPools.clear();

	descriptorSets.clear();
	screenSpaceDescriptorSets.clear();
	world3dDescriptorSets.clear();

	if (descriptorSetLayout != VK_NULL_HANDLE) {
		vkDestroyDescriptorSetLayout(
			device,
			descriptorSetLayout,
			nullptr
		);
		descriptorSetLayout = VK_NULL_HANDLE;
	}

	// Per-sheet instance buffers
	instanceBuffers.clear();
}

void SpriteRenderer::cleanup() {
	cleanupPipeline();

	// Sprite sheets (textures and atlas buffers)
	spriteSheets.clear();

	// Shared geometry buffers
	vertexBuffer.reset();
	indexBuffer.reset();
}

#define drawInit() \
    vkCmdBindPipeline( \
		commandBuffer, \
		VK_PIPELINE_BIND_POINT_GRAPHICS, \
		graphicsPipeline \
	); \
	\
	VkBuffer vertexBuffers[] = { \
		vertexBuffer->get(), \
		nullptr \
	}; \
	\
	VkDeviceSize offsets[] = { 0, 0 }; \

void SpriteRenderer::draw(
	VkCommandBuffer commandBuffer,
	uint32_t currentFrame
) {
	drawInit();
	// Descriptor set and index buffer only change between sheets;
	// consecutive collections of the same sheet reuse them.
	bool descriptorBound = false;
	bool indexBound = false;
	for (size_t sheetIndex = 0;
		sheetIndex < spriteSheets.size();
		++sheetIndex) {

		for (size_t instanceIndex = 0;
			instanceIndex
                < spriteSheets[sheetIndex]->getInstanceCollectionSize();
			++instanceIndex) {

            if (spriteSheets[sheetIndex]->getRenderSpace(instanceIndex)
                != RenderSpace::World) continue;
            auto batch = spriteSheets[sheetIndex]->getSprites(instanceIndex);

            // if sheet has no sprites
            if (batch->instances.empty()) {
                continue;
            }

            if (!descriptorBound) {
                VkDescriptorSet descriptorSet =
                    descriptorSets[sheetIndex][currentFrame];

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
                descriptorBound = true;
            }

            // Bind this sheet's instance buffer.
            vertexBuffers[1] =
                instanceBuffers[sheetIndex][instanceIndex][currentFrame]->get();

            vkCmdBindVertexBuffers(
                commandBuffer,
                0,
                2,
                vertexBuffers,
                offsets
            );

            if (!indexBound) {
                vkCmdBindIndexBuffer(
                    commandBuffer,
                    indexBuffer->get(),
                    0,
                    VK_INDEX_TYPE_UINT16
                );
                indexBound = true;
            }

            vkCmdDrawIndexed(
                commandBuffer,
                indexCount,
                static_cast<uint32_t>(batch->instances.size()),
                0,
                0,
                0
            );
		}
		descriptorBound = false;
	}
}

void SpriteRenderer::draw(
	VkCommandBuffer commandBuffer,
	uint32_t currentFrame,
	std::span<const SceneSheet> toDraw 
) {
	drawInit();
	// Rebind the descriptor set only when the sheet changes,
	// and the (identical) index buffer only once per call.
	uint32_t boundSheet = UINT32_MAX;
	bool indexBound = false;
	for (auto it = toDraw.begin(); it != toDraw.end(); ++it) {
		uint32_t sheetIndex = it->sheetIndex;
		for (auto instanceIndex : it->collections) {
            if (sheetIndex >= spriteSheets.size()) return;
            auto batch
				= spriteSheets[sheetIndex]->getSprites(instanceIndex);
            if (batch->space != RenderSpace::World) continue;
            if (batch->instances.empty()) {
                continue;
            }
            if (boundSheet != sheetIndex) {
                VkDescriptorSet descriptorSet =
                    descriptorSets[sheetIndex][currentFrame];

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
                boundSheet = sheetIndex;
            }

            // Bind this sheet's instance buffer.
            vertexBuffers[1] =
                instanceBuffers[sheetIndex][instanceIndex][currentFrame]->get();

            vkCmdBindVertexBuffers(
                commandBuffer,
                0,
                2,
                vertexBuffers,
                offsets
            );

            if (!indexBound) {
                vkCmdBindIndexBuffer(
                    commandBuffer,
                    indexBuffer->get(),
                    0,
                    VK_INDEX_TYPE_UINT16
                );
                indexBound = true;
            }

            vkCmdDrawIndexed(
                commandBuffer,
                indexCount,
                static_cast<uint32_t>(batch->instances.size()),
                0,
                0,
                0
            );
		}
	}
}

void SpriteRenderer::drawScreenSpace(
	VkCommandBuffer commandBuffer,
	uint32_t currentFrame,
	std::span<const SceneSheet> toDraw
) {
	// Viewport/scissor/pipeline/index state is identical for every
	// collection, so it is set once on the first drawable batch.
	// The space check still happens before any command is recorded,
	// so a world collection throws before touching the buffer.
	bool stateBound = false;
	uint32_t boundSheet = UINT32_MAX;
	for (auto it = toDraw.begin(); it != toDraw.end(); ++it) {
		uint32_t sheetIndex = it->sheetIndex;
		for (auto instanceIndex : it->collections) {
			if (sheetIndex >= spriteSheets.size()) return;
			auto batch
				= spriteSheets[sheetIndex]->getSprites(instanceIndex);
			if (batch->space != RenderSpace::Screen) {
				throw std::runtime_error(
					"Attempting to draw a non-screen sprite to screen space"
				);
			}
			if (batch->instances.empty()) {
				continue;
			}

			if (!stateBound) {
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

				vkCmdBindPipeline(
					commandBuffer,
					VK_PIPELINE_BIND_POINT_GRAPHICS,
					screenSpacePipeline
				);

				vkCmdBindIndexBuffer(
					commandBuffer,
					indexBuffer->get(),
					0,
					VK_INDEX_TYPE_UINT16
				);
				stateBound = true;
			}

			if (boundSheet != sheetIndex) {
				vkCmdBindDescriptorSets(
					commandBuffer,
					VK_PIPELINE_BIND_POINT_GRAPHICS,
					pipelineLayout,
					0,
					1,
					&screenSpaceDescriptorSets[sheetIndex][currentFrame],
					0,
					nullptr
				);
				boundSheet = sheetIndex;
			}

			VkDeviceSize offsets[] = { 0, 0 };

			VkBuffer buffers[] = {
				vertexBuffer->get(),
				instanceBuffers[sheetIndex][instanceIndex][currentFrame]->get()
			};

			vkCmdBindVertexBuffers(
				commandBuffer,
				0,
				2,
				buffers,
				offsets
			);

			vkCmdDrawIndexed(
				commandBuffer,
				indexCount,
				static_cast<uint32_t>(batch->instances.size()),
				0,
				0,
				0
			);
		}
	}
}

void SpriteRenderer::drawWorld3d(
	VkCommandBuffer commandBuffer,
	uint32_t currentFrame,
	std::span<const SceneSheet> toDraw
) {
	// Mirrors drawScreenSpace: viewport/scissor/pipeline/index
	// state is set once on the first drawable batch, and the
	// space check happens before any command is recorded.
	bool stateBound = false;
	uint32_t boundSheet = UINT32_MAX;
	for (auto it = toDraw.begin(); it != toDraw.end(); ++it) {
		uint32_t sheetIndex = it->sheetIndex;
		for (auto instanceIndex : it->collections) {
			if (sheetIndex >= spriteSheets.size()) return;
			auto batch
				= spriteSheets[sheetIndex]->getSprites(instanceIndex);
			if (batch->space != RenderSpace::World3d) {
				throw std::runtime_error(
					"Attempting to draw a non-world3d sprite to world3d space"
				);
			}
			if (batch->instances.empty()) {
				continue;
			}

			if (!stateBound) {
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

				vkCmdBindPipeline(
					commandBuffer,
					VK_PIPELINE_BIND_POINT_GRAPHICS,
					world3dPipeline
				);

				vkCmdBindIndexBuffer(
					commandBuffer,
					indexBuffer->get(),
					0,
					VK_INDEX_TYPE_UINT16
				);
				stateBound = true;
			}

			if (boundSheet != sheetIndex) {
				vkCmdBindDescriptorSets(
					commandBuffer,
					VK_PIPELINE_BIND_POINT_GRAPHICS,
					pipelineLayout,
					0,
					1,
					&world3dDescriptorSets[sheetIndex][currentFrame],
					0,
					nullptr
				);
				boundSheet = sheetIndex;
			}

			VkDeviceSize offsets[] = { 0, 0 };

			VkBuffer buffers[] = {
				vertexBuffer->get(),
				instanceBuffers[sheetIndex][instanceIndex][currentFrame]->get()
			};

			vkCmdBindVertexBuffers(
				commandBuffer,
				0,
				2,
				buffers,
				offsets
			);

			vkCmdDrawIndexed(
				commandBuffer,
				indexCount,
				static_cast<uint32_t>(batch->instances.size()),
				0,
				0,
				0
			);
		}
	}
}

uint32_t SpriteRenderer::loadSpriteSheet(
	const std::string& texturePath,
	const std::vector<SpriteUV>& sprites,
	//RenderSpace space,
	uint32_t maxInstances
) {
	spriteSheets.push_back(
		std::make_unique<SpriteSheet>(
			ctxt,
			texturePath,
			sprites,
			maxInstances
		)
	);

	dirty.push_back(std::vector<FrameDirtyFlags>());
	instanceBuffers.push_back(std::vector<FrameBuffers>());
	uint32_t sheetIndex = static_cast<uint32_t>(spriteSheets.size() - 1);
	if (inited) {
		// Only the new sheet needs GPU resources: pipelines,
		// descriptor sets and instance buffers of existing sheets
		// stay untouched instead of being rebuilt wholesale.
		createDescriptorPoolForSheet();
		createDescriptorSetsForSheet(sheetIndex);
		createScreenSpaceDescriptorSetsForSheet(sheetIndex);
		createWorld3dDescriptorSetsForSheet(sheetIndex);
	}
	return sheetIndex;
}

const std::optional<uint32_t> SpriteRenderer::addInstanceCollection(
	const uint32_t sheetIndex,
	RenderSpace space
) {
	if (sheetIndex >= spriteSheets.size()) {
		return std::nullopt;
	}
	auto collectionIndex
		= spriteSheets[sheetIndex]->addInstanceCollection(space);
	FrameDirtyFlags frameDirty{};
	frameDirty.fill(true);
	dirty[sheetIndex].push_back(
		frameDirty
	);


	if (inited) {
		createInstanceBuffers(sheetIndex);
	}

	return collectionIndex;
}

//uint32_t SpriteRenderer::addSpriteSheet(
//	std::unique_ptr<SpriteSheet> sheet
//) {
//	spriteSheets.push_back(std::move(spriteSheets));
//
//	return static_cast<uint32_t>(spriteSheets.size() - 1);
//}

SpriteID SpriteRenderer::addSprite(
	uint32_t sheetIndex,
	uint32_t instancesIndex,
	const SpriteInstance& instance
) {
	uint32_t spriteLocation 
		= spriteSheets[sheetIndex]->addSprite(instancesIndex, instance);

	for (auto& frameDirty : dirty[sheetIndex][instancesIndex]) {
		frameDirty = true;
	}

	return SpriteID{ 
		sheetIndex,
		instancesIndex,
		static_cast<uint32_t>(spriteLocation)
	};
}

bool SpriteRenderer::removeSprite(
	SpriteID id
) {
	if (id.sheetIndex >= spriteSheets.size()) {
		return false;
	}
	if (!spriteSheets[id.sheetIndex]->removeSprite(id.instanceIndex, id.sheetID)) {
		return false;
	}
	dirty[id.sheetIndex][id.instanceIndex].fill(true);
	return true;
}

SpriteInstance* SpriteRenderer::getSprite(SpriteID id) {
	if (id.sheetIndex >= spriteSheets.size()) {
		return nullptr;
	}

	auto location = spriteSheets[id.sheetIndex]->getSpriteLocation(
		id.instanceIndex,
		id.sheetID
	);

	if (!location.has_value()) {
		return nullptr;
	}

	dirty[id.sheetIndex][id.instanceIndex].fill(true);

	auto batch = spriteSheets[id.sheetIndex]->getSprites(id.instanceIndex);

	return (&batch->instances.at(*location));
}

std::optional<uint32_t> SpriteRenderer::getBatchAmount(
	uint32_t sheetIndex,
	uint32_t instanceIndex
) const {
	if (sheetIndex >= spriteSheets.size()) {
		return std::nullopt;
	}
	if (instanceIndex 
		>= spriteSheets[sheetIndex]->getInstanceCollectionSize()
    ) {
		return std::nullopt;
	}
	return static_cast<uint32_t>(
		spriteSheets[sheetIndex]->getInstanceCount(instanceIndex)
	);
}

SpriteInstances* const SpriteRenderer::getBatch(
	uint32_t sheetIndex,
	uint32_t instanceIndex
) {
	if (sheetIndex >= spriteSheets.size()) {
		return nullptr;
	}
	if (instanceIndex 
		>= spriteSheets[sheetIndex]->getInstanceCollectionSize()
    ) {
		return nullptr;
	}
	return spriteSheets[sheetIndex]->getSprites(instanceIndex);
}

void SpriteRenderer::createPipelineLayout() {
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
		throw std::runtime_error("Failed to create pipeline layout");
	}

}

void SpriteRenderer::createGraphicsPipeline() {
	auto vertShaderCode = readFile("shaders/sprite.vert.spv");
	auto fragShaderCode = readFile("shaders/sprite.frag.spv");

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


	std::array<VkVertexInputBindingDescription, 2>
		bindingDescriptions = {
		Vertex::getBindingDescription(),
		SpriteInstance::getBindingDescription()
	};

#pragma region Create attribute descriptions
	std::array<VkVertexInputAttributeDescription, 
		Vertex::ATTRIBUTE_COUNT + SpriteInstance::ATTRIBUTE_COUNT>
		attributeDescriptions{};

	auto vertexAttributes = Vertex::getAttributeDescriptions();
	auto instanceAttributes = SpriteInstance::getAttributeDescriptions();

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
#pragma endregion Create attribute descriptions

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
#if NDEBUG
		.cullMode = VK_CULL_MODE_BACK_BIT,
#else
		.cullMode = VK_CULL_MODE_NONE,
#endif // NDEBUG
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
		//.minSampleShading = 1.0f,
		//.pSampleMask = nullptr,
		//.alphaToCoverageEnable = VK_FALSE,
		//.alphaToOneEnable = VK_FALSE,
	};

	VkPipelineDepthStencilStateCreateInfo depthStencil{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
//#if NDEBUG
//		.depthTestEnable = VK_TRUE,
//		.depthWriteEnable = VK_TRUE,
//#else
//		.depthTestEnable = VK_FALSE,
//		.depthWriteEnable = VK_FALSE,
//#endif
		.depthTestEnable = VK_FALSE,
		.depthWriteEnable = VK_FALSE,
		.depthCompareOp = VK_COMPARE_OP_LESS,
		.depthBoundsTestEnable = VK_FALSE,
		.front = {},
		.back = {},
		.minDepthBounds = 0.0f,
		.maxDepthBounds = 1.0f,
	};

	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_TRUE,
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
		throw std::runtime_error("Failed to create graphics pipeline");
	}

	vkDestroyShaderModule(ctxt.getDevice(), fragShaderModule, nullptr);
	vkDestroyShaderModule(ctxt.getDevice(), vertShaderModule, nullptr);
}

void SpriteRenderer::createDescriptorSetLayout() {
	VkDescriptorSetLayoutBinding spriteTexture{
		.binding = 0,
		.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
		.pImmutableSamplers = nullptr,
	};

	VkDescriptorSetLayoutBinding cameraUBO{
		.binding = 1,
		.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT
	};

	VkDescriptorSetLayoutBinding atlasBinding{
		.binding = 2,
		.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
		.descriptorCount = 1,
		.stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
		.pImmutableSamplers = nullptr
	};

	std::array<VkDescriptorSetLayoutBinding, 3> bindings = {
		spriteTexture,
		cameraUBO,
		atlasBinding
	};

	VkDescriptorSetLayoutCreateInfo layoutInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
		.bindingCount = static_cast<uint32_t>(bindings.size()),
		.pBindings = bindings.data(),
	};

	if (vkCreateDescriptorSetLayout(
		ctxt.getDevice(), 
		&layoutInfo, 
		nullptr, 
		&descriptorSetLayout
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create descriptor set layout");
	}
}

void SpriteRenderer::createDescriptorPoolForSheet() {
	// World + screen-space + world3d sets for one sheet.
	const uint32_t totalSets =
		ctxt.MAX_FRAMES_IN_FLIGHT * 3;

	std::array<VkDescriptorPoolSize, 3> poolSizes{
		// Sprite texture descriptors
		VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
			.descriptorCount = totalSets,
		},
		// Camera UBO descriptors
		VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
			.descriptorCount = totalSets,
		},
		VkDescriptorPoolSize{
			.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
			.descriptorCount = totalSets,
		}
	};

	VkDescriptorPoolCreateInfo poolInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
		.maxSets = totalSets,
		.poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
		.pPoolSizes = poolSizes.data(),
	};

	VkDescriptorPool pool = VK_NULL_HANDLE;
	if (vkCreateDescriptorPool(
		ctxt.getDevice(),
		&poolInfo,
		nullptr,
		&pool
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create descriptor pool");
	}
	descriptorPools.push_back(pool);
}

void SpriteRenderer::createDescriptorSetsForSheet(
	uint32_t sheetIndex
) {
	std::vector<VkDescriptorSetLayout> layouts(
		VkContext::MAX_FRAMES_IN_FLIGHT,
		descriptorSetLayout
	);

	std::vector<VkDescriptorSet> allocatedSets(layouts.size());

	VkDescriptorSetAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = descriptorPools[sheetIndex],
		.descriptorSetCount = static_cast<uint32_t>(layouts.size()),
		.pSetLayouts = layouts.data()
	};

	if (vkAllocateDescriptorSets(
		ctxt.getDevice(),
		&allocInfo,
		allocatedSets.data()
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate descriptor sets");
	}

	descriptorSets.push_back({});
	for (size_t frame = 0;
		frame < VkContext::MAX_FRAMES_IN_FLIGHT;
		++frame) {
		descriptorSets[sheetIndex][frame] = allocatedSets[frame];
	}

	{
		SpriteSheet& sheet = *spriteSheets[sheetIndex];

		VkDescriptorImageInfo imageInfo{
			.sampler = sheet.getTexture().getSampler(),
			.imageView = sheet.getTexture().getImageView(),
			.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
		};

		VkDescriptorBufferInfo atlasInfo{
			.buffer = sheet.getAtlasBuffer().get(),
			.offset = 0,
			.range = sheet.getAtlasBufferSize()
		};

		for (size_t frame = 0;
			frame < VkContext::MAX_FRAMES_IN_FLIGHT;
			++frame) {
			VkDescriptorBufferInfo cameraInfo{
				.buffer = wub[frame]->get(),
				.offset = 0,
				.range = sizeof(CameraUBO)
			};

			VkDescriptorSet descriptorSet
				= descriptorSets[sheetIndex][frame];

			std::array<VkWriteDescriptorSet, 3> writes{};

			// Sprite texture
			writes[0] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = descriptorSet,
				.dstBinding = 0,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
				.pImageInfo = &imageInfo
			};

			// Camera UBO
			writes[1] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = descriptorSet,
				.dstBinding = 1,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
				.pBufferInfo = &cameraInfo,
			};

			// Sprite atlas metadata
			writes[2] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = descriptorSet,
				.dstBinding = 2,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				.pBufferInfo = &atlasInfo
			};

			vkUpdateDescriptorSets(
				ctxt.getDevice(),
				static_cast<uint32_t>(writes.size()),
				writes.data(),
				0,
				nullptr
			);
		}
	}
}

void SpriteRenderer::createScreenSpacePipeline() {
	auto vertShaderCode = readFile("shaders/sprite.vert.spv");
	auto fragShaderCode = readFile("shaders/sprite.frag.spv");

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


	std::array<VkVertexInputBindingDescription, 2>
		bindingDescriptions = {
		Vertex::getBindingDescription(),
		SpriteInstance::getBindingDescription()
	};

#pragma region Create attribute descriptions
	std::array<VkVertexInputAttributeDescription,
		Vertex::ATTRIBUTE_COUNT + SpriteInstance::ATTRIBUTE_COUNT>
		attributeDescriptions{};

	auto vertexAttributes = Vertex::getAttributeDescriptions();
	auto instanceAttributes = SpriteInstance::getAttributeDescriptions();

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
#pragma endregion Create attribute descriptions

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
#if NDEBUG
		.cullMode = VK_CULL_MODE_BACK_BIT,
#else
		.cullMode = VK_CULL_MODE_NONE,
#endif // NDEBUG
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
		//.minSampleShading = 1.0f,
		//.pSampleMask = nullptr,
		//.alphaToCoverageEnable = VK_FALSE,
		//.alphaToOneEnable = VK_FALSE,
	};

	VkPipelineDepthStencilStateCreateInfo depthStencil{
		.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
		// Screen-space sprites are UI drawn last, so they must
		// blend in draw order regardless of depth. All glyphs
		// use z = 0 (identical depth), so enabling depth
		// testing/writing in release made overlapping glyphs
		// fail LESS against each other once a real depth
		// attachment existed. Keep depth disabled in all
		// builds, like the world sprite pipeline.
		.depthTestEnable = VK_FALSE,
		.depthWriteEnable = VK_FALSE,
		.depthCompareOp = VK_COMPARE_OP_LESS,
		.depthBoundsTestEnable = VK_FALSE,
		.front = {},
		.back = {},
		.minDepthBounds = 0.0f,
		.maxDepthBounds = 1.0f,
	};

	VkPipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = VK_TRUE,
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
		&screenSpacePipeline
	) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to create screen-space graphics pipeline"
		);
	}

	vkDestroyShaderModule(ctxt.getDevice(), fragShaderModule, nullptr);
	vkDestroyShaderModule(ctxt.getDevice(), vertShaderModule, nullptr);
}

void SpriteRenderer::createWorld3dPipeline() {
	auto vertShaderCode = readFile("shaders/sprite3d.vert.spv");
	auto fragShaderCode = readFile("shaders/sprite3d.frag.spv");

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

	std::array<VkVertexInputBindingDescription, 2>
		bindingDescriptions = {
		Vertex::getBindingDescription(),
		SpriteInstance::getBindingDescription()
	};

#pragma region Create attribute descriptions
	std::array<VkVertexInputAttributeDescription,
		Vertex::ATTRIBUTE_COUNT + SpriteInstance::ATTRIBUTE_COUNT>
		attributeDescriptions{};

	auto vertexAttributes = Vertex::getAttributeDescriptions();
	auto instanceAttributes = SpriteInstance::getAttributeDescriptions();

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
#pragma endregion Create attribute descriptions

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
		// A billboard's winding depends on the camera right/up
		// basis, so never cull it.
		.cullMode = VK_CULL_MODE_NONE,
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
		// World3d sprites test and write depth, so occlusion is
		// decided by position, not draw order: a nearer sprite
		// passes LESS against a farther sprite's stored depth
		// (and vice versa), and meshes drawn first occlude
		// sprites behind them.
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
		.blendEnable = VK_TRUE,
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
		&world3dPipeline
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to create world3d graphics pipeline");
	}

	vkDestroyShaderModule(ctxt.getDevice(), fragShaderModule, nullptr);
	vkDestroyShaderModule(ctxt.getDevice(), vertShaderModule, nullptr);
}

void SpriteRenderer::createScreenSpaceDescriptorSetsForSheet(
	uint32_t sheetIndex
) {
	const uint32_t totalSets = VkContext::MAX_FRAMES_IN_FLIGHT;

	std::vector<VkDescriptorSetLayout> layouts(
		totalSets,
		descriptorSetLayout
	);

	std::vector<VkDescriptorSet> allocatedSets(totalSets);

	VkDescriptorSetAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = descriptorPools[sheetIndex],
		.descriptorSetCount = totalSets,
		.pSetLayouts = layouts.data()
	};
	if (vkAllocateDescriptorSets(
		ctxt.getDevice(),
		&allocInfo,
		allocatedSets.data()
	) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to allocate screen-space descriptor sets"
		);
	}

	screenSpaceDescriptorSets.push_back({});
	{
		SpriteSheet& sheet = *spriteSheets[sheetIndex];
		for (size_t frame = 0;
			frame < VkContext::MAX_FRAMES_IN_FLIGHT;
			++frame) {
			VkDescriptorSet set = allocatedSets[frame];

			VkDescriptorImageInfo imageInfo{
				.sampler = sheet.getTexture().getSampler(),
				.imageView = sheet.getTexture().getImageView(),
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
			};

			VkDescriptorBufferInfo cameraInfo{
				.buffer = sub[frame]->get(),
				.offset = 0,
				//.range = sizeof(CameraUBO)
				.range = VK_WHOLE_SIZE
			};

			VkDescriptorBufferInfo atlasInfo{

				.buffer = sheet.getAtlasBuffer().get(),
				.offset = 0,
				//.range = VK_WHOLE_SIZE
				.range = sheet.getAtlasBufferSize()
			};

			screenSpaceDescriptorSets[sheetIndex][frame] = set;

			std::array<VkWriteDescriptorSet, 3> writes{};

			writes[0] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 0,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
				.pImageInfo = &imageInfo
			};

			writes[1] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 1,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
				.pBufferInfo = &cameraInfo
			};

			writes[2] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 2,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				.pBufferInfo = &atlasInfo
			};

			vkUpdateDescriptorSets(
				ctxt.getDevice(),
				static_cast<uint32_t>(writes.size()),
				writes.data(),
				0,
				nullptr
			);
		}
	}
}

void SpriteRenderer::createWorld3dDescriptorSetsForSheet(
	uint32_t sheetIndex
) {
	const uint32_t totalSets = VkContext::MAX_FRAMES_IN_FLIGHT;

	std::vector<VkDescriptorSetLayout> layouts(
		totalSets,
		descriptorSetLayout
	);

	std::vector<VkDescriptorSet> allocatedSets(totalSets);

	VkDescriptorSetAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
		.descriptorPool = descriptorPools[sheetIndex],
		.descriptorSetCount = totalSets,
		.pSetLayouts = layouts.data()
	};
	if (vkAllocateDescriptorSets(
		ctxt.getDevice(),
		&allocInfo,
		allocatedSets.data()
	) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to allocate world3d descriptor sets"
		);
	}

	world3dDescriptorSets.push_back({});
	{
		SpriteSheet& sheet = *spriteSheets[sheetIndex];
		for (size_t frame = 0;
			frame < VkContext::MAX_FRAMES_IN_FLIGHT;
			++frame) {
			VkDescriptorSet set = allocatedSets[frame];

			VkDescriptorImageInfo imageInfo{
				.sampler = sheet.getTexture().getSampler(),
				.imageView = sheet.getTexture().getImageView(),
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
			};

			VkDescriptorBufferInfo cameraInfo{
				.buffer = w3ub[frame]->get(),
				.offset = 0,
				.range = sizeof(Camera3dUBO)
			};

			VkDescriptorBufferInfo atlasInfo{
				.buffer = sheet.getAtlasBuffer().get(),
				.offset = 0,
				.range = sheet.getAtlasBufferSize()
			};

			world3dDescriptorSets[sheetIndex][frame] = set;

			std::array<VkWriteDescriptorSet, 3> writes{};

			writes[0] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 0,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
				.pImageInfo = &imageInfo
			};

			writes[1] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 1,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
				.pBufferInfo = &cameraInfo
			};

			writes[2] = {
				.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
				.dstSet = set,
				.dstBinding = 2,
				.descriptorCount = 1,
				.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
				.pBufferInfo = &atlasInfo
			};

			vkUpdateDescriptorSets(
				ctxt.getDevice(),
				static_cast<uint32_t>(writes.size()),
				writes.data(),
				0,
				nullptr
			);
		}
	}
}

void SpriteRenderer::copyBuffer(
	VkBuffer srcBuffer,
	VkBuffer dstBuffer,
	VkDeviceSize size
) {
	VkCommandBufferAllocateInfo allocInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = ctxt.getCommandPool(),
		.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
		.commandBufferCount = 1,
	};

	VkCommandBuffer commandBuffer;

	if (vkAllocateCommandBuffers(
		ctxt.getDevice(),
		&allocInfo,
		&commandBuffer
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to allocate copy command buffer");
	}

	VkCommandBufferBeginInfo beginInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
	};

	if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
		vkFreeCommandBuffers(
			ctxt.getDevice(), ctxt.getCommandPool(), 1, &commandBuffer
		);
		throw std::runtime_error("Failed to begin copy command buffer");
	}

	VkBufferCopy copyRegion{
		.srcOffset = 0,
		.dstOffset = 0,
		.size = size,
	};

	vkCmdCopyBuffer(
		commandBuffer,
		srcBuffer,
		dstBuffer,
		1,
		&copyRegion
	);

	if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
		vkFreeCommandBuffers(
			ctxt.getDevice(), ctxt.getCommandPool(), 1, &commandBuffer
		);
		throw std::runtime_error("Failed to end copy command buffer");
	}

	VkSubmitInfo submitInfo{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffer,
	};

	VkResult result = vkQueueSubmit(
		ctxt.getGraphicsQueue(),
		1,
		&submitInfo,
		VK_NULL_HANDLE
	);

	if (result == VK_SUCCESS) {
		result = vkQueueWaitIdle(ctxt.getGraphicsQueue());
	}

	vkFreeCommandBuffers(
		ctxt.getDevice(),
		ctxt.getCommandPool(),
		1,
		&commandBuffer
	);

	if (result != VK_SUCCESS) {
		throw std::runtime_error("Failed to copy buffer");
	}
}

void SpriteRenderer::createVertexBuffer(
	const std::vector<Vertex>& vertices
) {
	// Vertex buffer
	VkDeviceSize vertexBufferSize =
		sizeof(vertices[0]) * vertices.size();

	Buffer stagingVertexBuffer(
		ctxt,
		vertexBufferSize,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	stagingVertexBuffer.write(
		vertices.data(), 
		vertexBufferSize,
		0
	);

	vertexBuffer = std::make_unique<Buffer>(
		ctxt,
		vertexBufferSize,
		VK_BUFFER_USAGE_TRANSFER_DST_BIT |
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
	);

	copyBuffer(
		stagingVertexBuffer.get(),
		vertexBuffer->get(),
		vertexBufferSize
	);
}

void SpriteRenderer::createIndexBuffer(
	const std::vector<uint16_t>& indices
) {
	// Index buffer
	VkDeviceSize indexBufferSize =
		sizeof(indices[0]) * indices.size();

	Buffer stagingIndexBuffer(
		ctxt,
		indexBufferSize,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	stagingIndexBuffer.write(
		indices.data(), 
		indexBufferSize,
		0
	);

	indexBuffer = std::make_unique<Buffer>(
		ctxt,
		indexBufferSize,
		VK_BUFFER_USAGE_TRANSFER_DST_BIT |
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
	);

	copyBuffer(
		stagingIndexBuffer.get(),
		indexBuffer->get(),
		indexBufferSize
	);
}

void SpriteRenderer::createVertexBuffer() {
	constexpr VkDeviceSize bufferSize = sizeof(vertices);

	vertexBuffer = std::make_unique<Buffer>(
		ctxt,
		bufferSize,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	vertexBuffer->write(
		vertices.data(),
		bufferSize,
		0
	);
}

void SpriteRenderer::createIndexBuffer() {
	constexpr VkDeviceSize bufferSize = sizeof(indices);

	indexBuffer = std::make_unique<Buffer>(
		ctxt,
		bufferSize,
		VK_BUFFER_USAGE_INDEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	indexBuffer->write(
		indices.data(),
		bufferSize,
		0
	);

	indexCount = indices.size();
}

void SpriteRenderer::createInstanceBuffer(
	const std::vector<SpriteInstance>& instances
) {
	VkDeviceSize bufferSize =
		sizeof(SpriteInstance) * instances.size();

	instanceBuffer = std::make_unique<Buffer>(
		ctxt,
		bufferSize,
		VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
		VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	);

	instanceBuffer->write(
		instances.data(),
		bufferSize,
		0
	);

	instanceCount = static_cast<uint32_t>(instances.size());
	//std::cout << instanceCount << std::endl;
}

void SpriteRenderer::createInstanceBuffers() {
	instanceBuffers.resize(spriteSheets.size());
	//dirty.resize(
	//	spriteSheets.size(),
	//	std::array<bool, 
	//	static_cast<uint32_t>(VkContext::MAX_FRAMES_IN_FLIGHT)>{}
	//);
	dirty.resize(spriteSheets.size());
	for (size_t sheet = 0; sheet < spriteSheets.size(); ++sheet) {
		dirty[sheet].resize(
			spriteSheets[sheet]->getInstanceCollectionSize()
		);
		for (auto& frameDirty : dirty[sheet]) {
			frameDirty.fill(false);
		}
	}


	for (size_t sheet = 0; sheet < spriteSheets.size(); ++sheet) {
		instanceBuffers[sheet].resize(
			spriteSheets[sheet]->getInstanceCollectionSize()
		);
		for (size_t instanceIndex = 0;
            instanceIndex < spriteSheets[sheet]->getInstanceCollectionSize();
            ++instanceIndex
			) {
            for (size_t frame = 0;
                frame < VkContext::MAX_FRAMES_IN_FLIGHT;
                ++frame) {

                instanceBuffers[sheet][instanceIndex][frame] =
                    std::make_unique<Buffer>(
                        ctxt,
                        spriteSheets[sheet]->getMaxInstances() 
                            * sizeof(SpriteInstance),
                        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
                            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                            VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                    );
            }
		}
	}
}

void SpriteRenderer::createInstanceBuffers(uint32_t sheetIndex) {
	auto& sheetBuffers = instanceBuffers[sheetIndex];
	sheetBuffers.emplace_back();

	for (size_t frame = 0;
		frame < VkContext::MAX_FRAMES_IN_FLIGHT;
		++frame) {
		sheetBuffers.back()[frame] = std::make_unique<Buffer>(
			ctxt,
			spriteSheets[sheetIndex]->getMaxInstances()
			* sizeof(SpriteInstance),
			VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
			VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
	}
}

void SpriteRenderer::updateInstanceBuffers(
	uint32_t currentFrame
) {
	for (size_t i = 0; i < spriteSheets.size(); ++i) {
		for (size_t j = 0; 
			j < spriteSheets[i]->getInstanceCollectionSize(); 
			++j
			) {

            if (!dirty[i][j][currentFrame]) continue;

            auto batch = spriteSheets[i]->getSprites(j);

			if (batch->instances.empty()) {
                dirty[i][j][currentFrame] = false;
                continue;
            }


            instanceBuffers[i][j][currentFrame]->write(
                batch->instances.data(),
                batch->instances.size() * sizeof(SpriteInstance),
                0
            );

            dirty[i][j][currentFrame] = false;
		}
	}
}

