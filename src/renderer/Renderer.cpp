#include "Renderer.h"
#include <stdexcept>
#include "scene/Camera.h"
#include <cstdint>
#include <memory>
#include <vector>
#include <GLFW/glfw3.h>
#include <glm/fwd.hpp>
#include <resources/Buffer.h>
#include <resources/Image.h>
#include <types/CameraUBO.h>
#include <types/Camera3dUBO.h>
#include <types/MeshVertex.h>
#include <types/MeshInstance.h>
#include <types/SpriteInstance.h>
#include <types/SpriteSheet.h>
#include <Vulkan/VkContext.h>
#include <vulkan/vulkan_core.h>
#include <string>
#include <types/SpriteUV.h>
#include <utility>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <chrono>
#include <span>
#include "config.h"
#include <array>
#include <optional>
#include <types/SceneSheet.h>

using Clock = std::chrono::steady_clock;

Renderer::Renderer() :
	camera(16.0f, 9.0f),
	camera3d(1280.0f, 720.0f),
#ifdef INCLUDE_LEGACY_TRIANGLE
	triangleRenderer(ctxt, renderPassManager),
#endif
	spriteRenderer(ctxt, renderPassManager),
	debugOverlay(ctxt, spriteRenderer), 
	meshRenderer(ctxt, renderPassManager) {
	mode = WindowMode::windowed;
}

void Renderer::initialize(
	const char progName[]
) {
	initWindow(progName);
	ctxt.initialize(window.get());


	renderPassManager.initialize(
		ctxt.getDevice(),
		ctxt.getSwapChainImageFormat()
	);

	renderPassManager.getMainRenderPass();

	createFramebuffers();

	imagesInFlight.assign(
		ctxt.getSwapChainImageViews().size(),
		VK_NULL_HANDLE
	);

	createUniformBuffers();
#ifdef INCLUDE_LEGACY_TRIANGLE
	triangleRenderer.initialize();
#endif

	constexpr char raw[] =
		"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
		"abcdefghijklmnopqrstuvwxyz"
		"0123456789\0\0\0"
		"!@#$%^&*()\0\0\0"
		",./<>?;':\"\0\0\0"
		"[]\\{}|-=_+`~\0";
	std::string alphabet(raw, sizeof(raw) - 1);
	std::string path = "assets/sprites/font[temp].png";
	debugOverlay.loadFont(
		path,
		generateGridUVs(444, 274, 32, 32, 1, 1),
		alphabet
	);

	meshRenderer.initialize(
		meshUniformBuffers
	);

	spriteRenderer.initialize(
		uniformBuffers,
		screenSpaceUniformBuffers,
		world3dUniformBuffers
	);
}

void Renderer::cleanup() {
	if (ctxt.getDevice() != VK_NULL_HANDLE) {
		vkDeviceWaitIdle(ctxt.getDevice());
	}
	meshRenderer.cleanup();
	spriteRenderer.cleanup();
#ifdef INCLUDE_LEGACY_TRIANGLE
	triangleRenderer.cleanup();
#endif
	cleanupUniformBuffers();
	cleanupFramebuffers();
	renderPassManager.cleanup();
	ctxt.cleanup();
	cleanupWindow();
}

uint32_t Renderer::loadSpriteSheet(
	std::string path,
	std::vector<SpriteUV> atlasSprites,
	//RenderSpace space,
	uint32_t maxInstances
) {
	return spriteRenderer.loadSpriteSheet(
		path,
		atlasSprites,
		//space,
		maxInstances
	);
}
std::optional<uint32_t> Renderer::addInstanceCollection(
	uint32_t sheetIndex,
	RenderSpace space
) {
	return spriteRenderer.addInstanceCollection(
		sheetIndex,
		space
	);
}



SpriteID Renderer::addSprite(
	uint32_t sheetID,
	uint32_t instanceIndex,
	SpriteInstance instance
) {
	return spriteRenderer.addSprite(
		sheetID,
		instanceIndex,
		instance
	);
}

uint32_t Renderer::loadMesh(
	const std::vector<MeshVertex>& vertices,
	const std::vector<uint32_t>& indices,
	uint32_t maxInstances
) {
	return meshRenderer.loadMesh(
		vertices,
		indices,
		maxInstances
	);
}

std::optional<uint32_t> Renderer::addMeshInstanceCollection(
	uint32_t meshIndex
) {
	return meshRenderer.addInstanceCollection(
		meshIndex
	);
}

MeshID Renderer::addMesh(
	uint32_t meshIndex,
	uint32_t collectionIndex,
	const MeshInstance& instance
) {
	return meshRenderer.addMesh(
		meshIndex,
		collectionIndex,
		instance
	);
}

bool Renderer::removeMesh(MeshID id) {
	return meshRenderer.removeMesh(id);
}

void Renderer::recreateSwapChain() {
	int width = 0;
	int height = 0;

	glfwGetFramebufferSize(window.get(), &width, &height);

	while (width == 0 || height == 0) {
		if (glfwWindowShouldClose(window.get())) {
			return;
		}

		glfwWaitEvents();
		glfwGetFramebufferSize(window.get(), &width, &height);
	}

	if (vkDeviceWaitIdle(ctxt.getDevice()) != VK_SUCCESS) {
		throw std::runtime_error("Failed to wait for device idle");
	}

	cleanupFramebuffers();

	ctxt.cleanupSwapChain();
	ctxt.recreateSwapChain();

	createFramebuffers();

	imagesInFlight.assign(
		ctxt.getSwapChainImageViews().size(),
		VK_NULL_HANDLE
	);

	resize({ static_cast<uint32_t>(width), static_cast<uint32_t>(height) });

	framebufferResized = false;
}

GLFWwindow* Renderer::getWindow() const {
	return window.get();
}

double Renderer::getGPUFrameTime() const {
	return this->gpuFrameTime;
}

void Renderer::setResizeCallback(ResizeCallback callback) {
	onResizeCallback = std::move(callback);
}

void Renderer::setKeyCallback(KeyCallback callback) {
	onKeyCallback = std::move(callback);
}

void Renderer::setFocusCallback(FocusCallback callback) {
	onFocusCallback = std::move(callback);
}

void Renderer::setMoveCallback(MoveCallback callback) {
	onMoveCallback = std::move(callback);
}

void Renderer::framebufferResizeCallback(
	GLFWwindow* window,
	int width,
	int height
) {
	auto* renderer = static_cast<Renderer*>(
		glfwGetWindowUserPointer(window)
	);

	if (renderer) {
		renderer->framebufferResized = true;
	}

	if (renderer->onResizeCallback) {
		renderer->onResizeCallback(width, height);
	}
}

bool Renderer::shouldClose() const {
	return glfwWindowShouldClose(window.get());
}

void Renderer::setShouldClose() const {
	glfwSetWindowShouldClose(window.get(), 1);
}

void Renderer::pollEvents() const {
	glfwPollEvents();
}

void Renderer::setMode(WindowMode newMode) {
	if (mode == newMode) {
#ifndef NDEBUG
		std::cout << "already " << mode << std::endl;
		//std::cout << std::format("already {}", mode) << std::endl;
#endif // !NDEBUG
		return;
	}

	if (mode == WindowMode::windowed) {
		glfwGetWindowPos(window.get(), &prevX, &prevY);
		glfwGetWindowSize(window.get(), &prevWidth, &prevHeight);
	}

	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* vidMode = glfwGetVideoMode(monitor);

	switch (newMode) {
	case WindowMode::windowed:
		glfwSetWindowAttrib(window.get(), GLFW_DECORATED, GLFW_TRUE);
		glfwSetWindowMonitor(window.get(), nullptr, prevX, prevY, prevWidth, prevHeight, GLFW_DONT_CARE);
		break;
	case WindowMode::borderless:
        glfwSetWindowMonitor(window.get(), monitor, 0, 0, vidMode->width, vidMode->height, vidMode->refreshRate);
		break;
	case WindowMode::fullscreen:
		glfwSetWindowMonitor(window.get(), monitor, 0, 0, desiredW, desiredH, desiredHz);
		break;
	}
	mode = newMode;
	std::cout << "switched to " << mode << std::endl;
}

WindowMode Renderer::getMode() const {
	return this->mode;
}

void Renderer::createFramebuffers() {
	const auto& imageViews = ctxt.getSwapChainImageViews();
	VkExtent2D extent = ctxt.getSwapChainExtent();

	swapChainFramebuffers.resize(imageViews.size());
	depthImages.resize(imageViews.size());

	for (size_t i = 0; i < imageViews.size(); i++) {
		depthImages[i] = std::make_unique<Image>(
			ctxt,
			extent.width,
			extent.height,
			VK_FORMAT_D32_SFLOAT,
			VK_IMAGE_TILING_OPTIMAL,
			VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
			VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
			VK_IMAGE_ASPECT_DEPTH_BIT
		);

		VkImageView attachments[] = {
			imageViews[i],
			depthImages[i]->getView()
		};

		VkFramebufferCreateInfo framebufferInfo{
			.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
			.renderPass = renderPassManager.getMainRenderPass(),
			.attachmentCount = 2,
			.pAttachments = attachments,
			.width = extent.width,
			.height = extent.height,
			.layers = 1
		};

		if (vkCreateFramebuffer(
			ctxt.getDevice(),
			&framebufferInfo,
			nullptr,
			&swapChainFramebuffers[i]
		) != VK_SUCCESS) {
			throw std::runtime_error("Failed to create framebuffer!");
		}
	}
}

void Renderer::cleanupFramebuffers() {
	for (auto framebuffer : swapChainFramebuffers) {
		vkDestroyFramebuffer(
			ctxt.getDevice(),
			framebuffer,
			nullptr
		);
	}

	swapChainFramebuffers.clear();

	for (auto& depthImage : depthImages) {
		depthImage.reset();
	}
	depthImages.clear();
}

void Renderer::drawFrame(
	std::span<const SceneSheet> toDraw,
	glm::vec4 clearColor
) {
	VkDevice device = ctxt.getDevice();

	const FrameData& frame =
		ctxt.getFrameData(currentFrame);

	// Wait for frame's previous gpu work
	if (vkWaitForFences(
		device,
		1,
		&frame.inFlightFence,
		VK_TRUE,
		UINT64_MAX
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed waiting for frame fence");
	}

	// Acquire a swapchain image
	uint32_t imageIndex = 0;
	VkResult result = vkAcquireNextImageKHR(
		device,
		ctxt.getSwapChain(),
		UINT64_MAX,
		frame.imageAvailableSemaphore,
		VK_NULL_HANDLE,
		&imageIndex
	);

	if (result == VK_ERROR_OUT_OF_DATE_KHR) {
		recreateSwapChain();
		return;
	}

	if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
		throw std::runtime_error("Failed to acquire swapchain image");
	}
	bool suboptimal = result == VK_SUBOPTIMAL_KHR;

	// Wait if image is still being used by another frame
	if (imagesInFlight[imageIndex] != VK_NULL_HANDLE) {
		if (vkWaitForFences(
			device,
			1,
			&imagesInFlight[imageIndex],
			VK_TRUE,
			UINT64_MAX
		) != VK_SUCCESS) {
			throw std::runtime_error(
				"Failed waiting for image fence"
			);
		}
	}
	imagesInFlight[imageIndex] = frame.inFlightFence;

	uint64_t timestamps[2]{};
	if (frame.hasTimestampResults) {
		VkResult frameResult = vkGetQueryPoolResults(
			device,
			frame.timestampQueryPool,
			0,
			2,
			sizeof(timestamps),
			timestamps,
			sizeof(uint64_t),
			VK_QUERY_RESULT_64_BIT
		);
		gpuFrameTime = (timestamps[1] - timestamps[0]) *
			ctxt.getProperties().limits.timestampPeriod / 1'000'000.0;
	}

	// Reset command buffer
	VkCommandBuffer commandBuffer =
		ctxt.getCommandBuffer(currentFrame);

	if (vkResetCommandBuffer(commandBuffer, 0) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to reset command buffer!"
		);
	}


	auto start = Clock::now();
	updateUniformBuffer(currentFrame);
	updateCamera3dUniformBuffer(currentFrame);
	updateWorld3dUniformBuffer(currentFrame);

	auto start2 = Clock::now();
	meshRenderer.updateInstanceBuffers(currentFrame);
	spriteRenderer.updateInstanceBuffers(currentFrame);
	instanceBufferUpdateTime = std::chrono::duration<float, std::milli>(
		Clock::now() - start2
	).count();
	bufferUpdateTime = std::chrono::duration<float, std::milli>(
		Clock::now() - start
	).count();

	start = Clock::now();
	// Record rendering commands
	recordCommandBuffer(
		toDraw,
		commandBuffer, 
		imageIndex,
		clearColor,
		ctxt.frameData[currentFrame]
	);
	commandRecordingTime = std::chrono::duration<float, std::milli>(
		Clock::now() - start
	).count();

	// Reset fence 
	if (vkResetFences(device, 1, &frame.inFlightFence)
		!= VK_SUCCESS) {
		throw std::runtime_error("Failed to reset frame fence!");
	}

	// Submit command buffer
	VkPipelineStageFlags waitStages[] = {
		VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	};

	VkSemaphore signalSemaphore =
		ctxt.getRenderFinishedSemaphore(imageIndex);

	VkSubmitInfo submitInfo{
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &frame.imageAvailableSemaphore,
		.pWaitDstStageMask = waitStages,
		.commandBufferCount = 1,
		.pCommandBuffers = &commandBuffer,
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &signalSemaphore
	};

	start = Clock::now();

	if (vkQueueSubmit(
		ctxt.getGraphicsQueue(),
		1,
		&submitInfo,
		frame.inFlightFence
	) != VK_SUCCESS) {
		throw std::runtime_error("Failed to submit draw command!");
	}

	queueSubmitTime = std::chrono::duration<float, std::milli>(
		Clock::now() - start
	).count();

	// Present image
	VkSwapchainKHR swapChain = ctxt.getSwapChain();

	VkPresentInfoKHR presentInfo{
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &signalSemaphore,
		.swapchainCount = 1,
		.pSwapchains = &swapChain,
		.pImageIndices = &imageIndex
	};

	start = Clock::now();
	result = vkQueuePresentKHR(
		ctxt.getPresentQueue(),
		&presentInfo
	);

	presentTime = std::chrono::duration<float, std::milli>(
		Clock::now() - start
	).count();

	if (result != VK_SUCCESS &&
		result != VK_SUBOPTIMAL_KHR &&
		result != VK_ERROR_OUT_OF_DATE_KHR) {
		throw std::runtime_error("Failed to present swapchain image!");
	}

	if (framebufferResized ||
		suboptimal ||
		result == VK_ERROR_OUT_OF_DATE_KHR ||
		result == VK_SUBOPTIMAL_KHR) {

		framebufferResized = false;
		recreateSwapChain();
	}

	currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Renderer::printAbsolute(
	std::string text,
	glm::vec3 pos,
	glm::vec4 color
) {
	debugOverlay.print(
		text,
		pos,
		color
	);
}

void Renderer::printLeftAligned(
	std::string text,
	int row,
	glm::vec4 color
) {
	//debugOverlay.print(text, position, color);
	debugOverlay.printLeft(text, row, color);
}

void Renderer::printRightAligned(
	std::string text,
	int row,
	glm::vec4 color
) {
	debugOverlay.printRight(text, row, color);
}

void Renderer::flush() {
	debugOverlay.draw();
}

void Renderer::clearDebugText() {
	debugOverlay.clear();
}

void Renderer::setViewportScissor(
	VkCommandBuffer commandBuffer
) {
    VkViewport viewport{
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(ctxt.getSwapChainExtent().width),
        .height = static_cast<float>(ctxt.getSwapChainExtent().height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{
        .offset = {0, 0},
        .extent = ctxt.getSwapChainExtent(),
    };
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
}

void Renderer::recordCommandBuffer(
    std::span<const SceneSheet> toDraw,
	VkCommandBuffer commandBuffer,
	uint32_t imageIndex,
	glm::vec4 clearColor,
	FrameData& frame
) {
	VkCommandBufferBeginInfo beginInfo{
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO
	};

	if (vkBeginCommandBuffer(
		commandBuffer,
		&beginInfo
	) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to begin recording command buffer!"
		);
	}

	VkClearValue clearValues[2] = {
		{
			.color = {{0.05f, 0.05f, 0.08f, 1.0f}}
		},
		{
			.depthStencil = {1.0f, 0}
		}
	};

	VkRenderPassBeginInfo renderPassInfo{
		.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
		.renderPass = renderPassManager.getMainRenderPass(),
		.framebuffer = swapChainFramebuffers.at(imageIndex),
		.renderArea = {
			.offset = {0, 0},
			.extent = ctxt.getSwapChainExtent()
		},
		.clearValueCount = 2,
		.pClearValues = clearValues
	};

	vkCmdResetQueryPool(
		commandBuffer,
		frame.timestampQueryPool,
		0,
		2
	);

	vkCmdBeginRenderPass(
		commandBuffer,
		&renderPassInfo,
		VK_SUBPASS_CONTENTS_INLINE
	);

	vkCmdWriteTimestamp(
		commandBuffer,
		VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
		frame.timestampQueryPool,
		0
	);

	setViewportScissor(commandBuffer);

	meshRenderer.draw(
		commandBuffer,
		currentFrame
	);
#ifdef INCLUDE_LEGACY_TRIANGLE
	triangleRenderer.draw(commandBuffer);
#endif
	spriteRenderer.draw(
		commandBuffer,
		currentFrame,
		toDraw
	);
	// toDraw mixes World and World3d collections, and drawWorld3d
	// throws on any non-World3d collection (like drawScreenSpace,
	// which is only ever called with a pre-filtered selection).
	// Filter to World3d collections here so the demo's World
	// collections do not trip that check.
	std::vector<SceneSheet> world3dDraw;
	for (const auto& sheet : toDraw) {
		std::vector<uint32_t> world3dCollections;
		for (uint32_t collectionIndex : sheet.collections) {
			auto* batch =
				spriteRenderer.getBatch(sheet.sheetIndex, collectionIndex);
			if (batch && batch->space == RenderSpace::World3d) {
				world3dCollections.push_back(collectionIndex);
			}
		}
		if (!world3dCollections.empty()) {
			world3dDraw.push_back(
				{ sheet.sheetIndex, world3dCollections }
			);
		}
	}
	spriteRenderer.drawWorld3d(
		commandBuffer,
		currentFrame,
		world3dDraw
	);
	std::vector<SceneSheet> screenDraw{
		{ debugOverlay.getSheetIndex(),{ 0 } }
	};
	spriteRenderer.drawScreenSpace(
		commandBuffer,
		currentFrame,
		screenDraw
		//std::array<uint32_t, 1>{ debugOverlay.getSheetIndex() },
		//std::array<uint32_t, 1>{ 0 }
	);

	vkCmdWriteTimestamp(
		commandBuffer,
		VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
		frame.timestampQueryPool,
		1
	);

	vkCmdEndRenderPass(commandBuffer);

	if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
		throw std::runtime_error(
			"Failed to record command buffer!"
		);
	}
	frame.hasTimestampResults = true;
}

void Renderer::createUniformBuffers() {
	for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
		uniformBuffers[i] = std::make_unique<Buffer>(
			ctxt,
			sizeof(CameraUBO),
			VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
		screenSpaceUniformBuffers[i] = std::make_unique<Buffer>(
			ctxt,
			sizeof(CameraUBO),
			VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
		meshUniformBuffers[i] = std::make_unique<Buffer>(
			ctxt,
			sizeof(CameraUBO),
			VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
		world3dUniformBuffers[i] = std::make_unique<Buffer>(
			ctxt,
			sizeof(Camera3dUBO),
			VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
			VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT
				| VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
		);
		CameraUBO ubo{
			.view = glm::mat4(1.0f),
			.projection = glm::ortho(
				0.0f,
				static_cast<float>(ctxt.getSwapChainExtent().width),
				0.0f,
				static_cast<float>(ctxt.getSwapChainExtent().height),
				-1.0f,
				1.0f
			)
		};
		screenSpaceUniformBuffers[i]->write(&ubo, sizeof(ubo), 0);
	};
}

void Renderer::updateUniformBuffer(
	uint32_t currentFrame
) {
	CameraUBO ubo{};
	
	ubo.view = camera.getViewMatrix();
	ubo.projection = camera.getProjectionMatrix();


	uniformBuffers[currentFrame]->write(
		&ubo,
		sizeof(ubo),
		0
	);
}

void Renderer::updateCamera3dUniformBuffer(
	uint32_t currentFrame
) {
	CameraUBO ubo{};

	ubo.view = camera3d.getViewMatrix();
	ubo.projection = camera3d.getProjectionMatrix();

	meshUniformBuffers[currentFrame]->write(
		&ubo,
		sizeof(ubo),
		0
	);
}

void Renderer::updateWorld3dUniformBuffer(
	uint32_t currentFrame
) {
	Camera3dUBO ubo{};

	ubo.view = camera3d.getViewMatrix();
	ubo.projection = camera3d.getProjectionMatrix();
	ubo.right = glm::vec4(camera3d.getRight(), 0.0f);
	ubo.up = glm::vec4(camera3d.getUp(), 0.0f);

	world3dUniformBuffers[currentFrame]->write(
		&ubo,
		sizeof(ubo),
		0
	);
}

void Renderer::updateScreenSpaceUniformBuffers() {
	VkExtent2D extent = ctxt.getSwapChainExtent();

	CameraUBO ubo{
		.view = glm::mat4(1.0f),
		.projection = glm::ortho(
			0.0f,
			static_cast<float>(extent.width),
			0.0f,
			static_cast<float>(extent.height),
			-1.0f,
			1.0f
		)
	};

	for (auto& buffer : screenSpaceUniformBuffers) {
		buffer->write(&ubo, sizeof(ubo), 0);
	}
}

void Renderer::cleanupUniformBuffers() {
	for (auto& buffer : uniformBuffers) {
		buffer.reset();
	}

	for (auto& buffer : screenSpaceUniformBuffers) {
		buffer.reset();
	}

	for (auto& buffer : meshUniformBuffers) {
		buffer.reset();
	}

	for (auto& buffer : world3dUniformBuffers) {
		buffer.reset();
	}
}


void Renderer::initWindow(const char progName[]) {
	if (glfwInit() != GLFW_TRUE) {
		throw std::runtime_error("Failed to initialize GLFW");
	}
	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	GLFWwindow* rawWindow = glfwCreateWindow(
		WIDTH, HEIGHT, progName, nullptr, nullptr
	);

	if (!rawWindow) {
		glfwTerminate();
		throw std::runtime_error("Failed to create window");
	}

	window.reset(rawWindow);

	glfwSetWindowUserPointer(window.get(), this);

	glfwSetFramebufferSizeCallback(
		window.get(),
		framebufferResizeCallback
	);

	glfwSetKeyCallback(
		window.get(),
		[](GLFWwindow* win, int key, int scancode, int action, int mods) {
			auto* renderer =
				static_cast<Renderer*>(glfwGetWindowUserPointer(win));
			if (renderer && renderer->onKeyCallback) {
				renderer->onKeyCallback(key, scancode, action, mods);
			}
		}
	);

	glfwSetWindowFocusCallback(
		window.get(),
		[](GLFWwindow* win, int focused) {
			auto* renderer =
				static_cast<Renderer*>(glfwGetWindowUserPointer(win));
			if(renderer && renderer->onFocusCallback) {
				renderer->onFocusCallback(focused == GLFW_TRUE);
			}
		}
	);

	glfwSetWindowPosCallback(
		window.get(),
		[](GLFWwindow* win, int xpos, int ypos) {
			auto* renderer = static_cast<Renderer*>(glfwGetWindowUserPointer(win));
			if (renderer && renderer->onMoveCallback) {
				renderer->onMoveCallback(xpos, ypos);
			}
		}
	);
}

void Renderer::cleanupWindow() {
	window.reset();
	glfwTerminate();
}

