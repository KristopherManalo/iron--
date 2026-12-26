#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <memory>
#include <string>

#include "Vulkan/VkContext.h"
#include "renderer/RenderPassManager.h"
#include "scene/Camera.h"

#include <cstdint>
#include <vector>
#include <glm/fwd.hpp>

#include <functional>

#define DEFAULT_CLEAR_COLOR glm::vec4(0.05f, 0.05f, 0.08f, 1.0f)

#pragma region sub-renderer includes
#include "renderer/TriangleRenderer.h"
#include "renderer/SpriteRenderer.h"
#include "renderer/DebugOverlay.h"
#pragma endregion
#include "resources/Buffer.h"
#include "vulkan/vulkan_core.h"
#include <array>
#include <ostream>
#include <string_view>
#include "config.h"
#include <types/SpriteUV.h>
#include <types/SpriteSheet.h>
#include <types/SpriteInstance.h>

enum WindowMode {
    windowed,
    fullscreen,
    borderless
};
constexpr std::string_view to_string(WindowMode mode) noexcept {
    switch (mode) {
    case WindowMode::windowed:
        return "windowed";
    case WindowMode::fullscreen:
        return "fullscreen";
    case WindowMode::borderless:
        return "borderless";
    }
    return "unknown";
}
inline std::ostream& operator<<(std::ostream& os, WindowMode mode) {
    return os << to_string(mode);
}

/// @brief Renderer class that polls
/// sub-renderers to fill a commandbuffer
/// Exposes buffer and record command buffer frametime
class Renderer {
public:
    using KeyCallback = std::function<void(
        int key,
        int scancode,
        int action,
        int mods
    )>;
    using FocusCallback = std::function<void(
        bool focused
    )>;
    using ResizeCallback = std::function<void(
        int width, 
        int height
    )>;
    using MoveCallback = std::function<void(
        int xpos, int ypos
    )>;

    VkContext ctxt;
    Camera camera;
    bool showDebug = false;
    bool VSyncOn = true;

    float bufferUpdateTime = 0.0f;
    float instanceBufferUpdateTime = 0.0f;
    float commandRecordingTime = 0.0f;
    float queueSubmitTime = 0.0f;
    float presentTime = 0.0f;

    /// @briefInitializes any necesarry
    /// sub-renderers
    Renderer();

    bool framebufferResized = false;

    /// @brief Initializes renderer.
    /// @param progName Name of window
    void initialize(
        const char progName[]
    );

    /// @brief Performs cleanup operations.
    void cleanup();

    uint32_t loadSpriteSheet(
        std::string path,
        std::vector<SpriteUV> atlasSprites,
        RenderSpace space = RenderSpace::World,
        uint32_t maxInstances = 252
    );

    SpriteID addSprite(
        uint32_t sheetID,
        SpriteInstance instance
    );
    
    /// @brief Tells renderer to draw a frame.
    /// @param clearColor Background color
    void drawFrame(
        glm::vec4 clearColor = DEFAULT_CLEAR_COLOR
    );

#define DEFAULT_COLOR {0.0f, 0.0f, 0.0f, 1.0f}
    void printAbsolute(
        std::string text,
        glm::vec3 pos,
        glm::vec4 color = DEFAULT_COLOR
    );

    void printLeftAligned(
        std::string text,
        int row,
        glm::vec4 color = DEFAULT_COLOR
    );

    void printRightAligned(
        std::string text,
        int row,
        glm::vec4 color = DEFAULT_COLOR
    );

    void flush();

    void resize(VkExtent2D extent) {
        updateScreenSpaceUniformBuffers();
        debugOverlay.resize(extent);
    }

    void clearDebugText();

    void recreateSwapChain();

    GLFWwindow* getWindow() const;

    double getGPUFrameTime() const;

    void setResizeCallback(ResizeCallback callback);

    void setKeyCallback(KeyCallback callback);

    void setFocusCallback(FocusCallback callback);

    void setMoveCallback(MoveCallback callback);

    bool shouldClose() const;

    void setShouldClose() const;

    void pollEvents() const;

    void setMode(WindowMode newMode);

    WindowMode getMode() const;
private:
    static constexpr int WIDTH = 1280;
    static constexpr int HEIGHT = 720;

    int prevX = 0;
    int prevY = 0;
    int prevWidth = WIDTH;
    int prevHeight = HEIGHT;
    int desiredW = 1920;
    int desiredH = 1080;
    int desiredHz = 60;
    WindowMode mode;

    KeyCallback onKeyCallback;
    FocusCallback onFocusCallback;
    ResizeCallback onResizeCallback;
    MoveCallback onMoveCallback;

    static constexpr size_t MAX_FRAMES_IN_FLIGHT =
        VkContext::MAX_FRAMES_IN_FLIGHT;
    
    size_t currentFrame = 0;

    std::vector<VkFence> imagesInFlight;

    RenderPassManager renderPassManager;
#ifdef INCLUDE_LEGACY_TRIANGLE
    TriangleRenderer triangleRenderer;
#endif
    SpriteRenderer spriteRenderer;
    DebugOverlay debugOverlay;

    std::vector<VkFramebuffer> swapChainFramebuffers;


    std::array<
        std::unique_ptr<Buffer>, 
        MAX_FRAMES_IN_FLIGHT
    > uniformBuffers;
    std::array<
        std::unique_ptr<Buffer>,
        VkContext::MAX_FRAMES_IN_FLIGHT
    > screenSpaceUniformBuffers;

    double gpuFrameTime;

    void createFramebuffers();
    void cleanupFramebuffers();

    void setViewportScissor(
        VkCommandBuffer commandBuffer
    );

    void recordCommandBuffer(
        VkCommandBuffer commandBuffer,
        uint32_t imageIndex,
        glm::vec4 clearColor,
        FrameData& frame
    );

    static void framebufferResizeCallback(
        GLFWwindow*,
        int width,
        int height
    );

    void createUniformBuffers();
    void updateUniformBuffer(uint32_t currentFrame);
    void updateScreenSpaceUniformBuffers();
    void cleanupUniformBuffers();

    void initWindow(const char[]);
    void cleanupWindow();
    struct WindowCleanup {
        void operator()(GLFWwindow* window) const {
            if (window) {
                glfwDestroyWindow(window);
            }
        }
    };
    std::unique_ptr<GLFWwindow, WindowCleanup> window{ nullptr };


};

