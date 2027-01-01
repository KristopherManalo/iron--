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
#include "renderer/MeshRenderer.h"
#include "renderer/DebugOverlay.h"
#pragma endregion
#include "resources/Buffer.h"
#include "resources/Image.h"
#include "vulkan/vulkan_core.h"
#include <array>
#include <ostream>
#include <string_view>
#include "config.h"
#include <types/SpriteUV.h>
#include <types/SpriteSheet.h>
#include <types/SpriteInstance.h>
#include <span>
#include <types/SceneSheet.h>
#include <types/MeshVertex.h>
#include <types/MeshInstance.h>
#include <optional>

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
    Camera3d camera3d;
    bool showDebug = false;
    bool VSyncOn = true;

    float bufferUpdateTime = 0.0f;
    float instanceBufferUpdateTime = 0.0f;
    float commandRecordingTime = 0.0f;
    float queueSubmitTime = 0.0f;
    float presentTime = 0.0f;

    bool framebufferResized = false;

    RenderPassManager renderPassManager;
#ifdef INCLUDE_LEGACY_TRIANGLE
    TriangleRenderer triangleRenderer;
#endif
    SpriteRenderer spriteRenderer;
    DebugOverlay debugOverlay;
    MeshRenderer meshRenderer;


    /// @briefInitializes any necesarry
    /// sub-renderers
    Renderer();

    /// @brief Initializes renderer.
    /// @param progName Name of window
    void initialize(
        const char progName[]
    );

    /// @brief Performs cleanup operations.
    void cleanup();

    /// @brief Loads sprite sheet into the
    /// sprite renderer.
    /// @param path Path to sprite sheet.
    /// @param atlasSprites Definition of sprites in sheet.
    /// @param space (Optional) Renderspace of sheet.
    /// @param maxInstances (Optional) Maximum number of instances.
    /// @return Index of sprite sheet.
    uint32_t loadSpriteSheet(
        std::string path,
        std::vector<SpriteUV> atlasSprites,
        //RenderSpace space = RenderSpace::World,
        uint32_t maxInstances = 252
    );

    /// @brief Creates collection to add sprites.
    /// @param sheetIndex Sheet to bind collection to.
    /// @param space Rendering space of collection.
    /// @return Index of container if valid, else std::nullopt.
    std::optional<uint32_t> addInstanceCollection(
        uint32_t sheetIndex,
        RenderSpace space
    );

    /// @brief Adds instance to sprite renderer's
    /// array of sprite instances.
    /// @param sheetID Index of sprite sheet.
    /// @param instance Data of instance.
    /// @return {sheet index, sprite index} of sprite instance.
    SpriteID addSprite(
        uint32_t sheetID,
        uint32_t instanceIndex,
        SpriteInstance instance
    );

    /// @brief Loads a raw 3D mesh into the mesh renderer.
    /// @param vertices Mesh vertices.
    /// @param indices Triangle indices.
    /// @param maxInstances (Optional) Maximum instances per collection.
    /// @return Index of mesh.
    uint32_t loadMesh(
        const std::vector<MeshVertex>& vertices,
        const std::vector<uint32_t>& indices,
        uint32_t maxInstances = 256
    );

    /// @brief Creates a collection to add mesh instances.
    /// @param meshIndex Mesh to bind collection to.
    /// @return Index of container if valid, else std::nullopt.
    std::optional<uint32_t> addMeshInstanceCollection(
        uint32_t meshIndex
    );

    /// @brief Adds an instance to the mesh renderer's
    /// array of mesh instances.
    /// @param meshIndex Index of mesh.
    /// @param collectionIndex Index of collection.
    /// @param instance Data of instance.
    /// @return MeshID identifying the instance.
    MeshID addMesh(
        uint32_t meshIndex,
        uint32_t collectionIndex,
        const MeshInstance& instance
    );

    /// @brief Removes a mesh instance by MeshID.
    /// @param id MeshID of instance to remove.
    /// @return True if success, else false.
    bool removeMesh(MeshID id);
    
    /// @brief Tells renderer to draw a frame.
    /// @param toDraw SpriteSheets to draw
    /// @param clearColor Background color
    void drawFrame(
        //std::span<const uint32_t> toDraw,
        std::span<const SceneSheet> toDraw,
        glm::vec4 clearColor = DEFAULT_CLEAR_COLOR
    );

#define DEFAULT_COLOR {0.0f, 0.0f, 0.0f, 1.0f}
    /// @brief Prints text to debug overlay
    /// from absolute position.
    /// Successive characters will move rightwards.
    ///
    /// Text does not wrap.
    /// @param text Chars to print.
    /// @param pos Position to start printing.
    /// @param color (Optional) Color of text.
    void printAbsolute(
        std::string text,
        glm::vec3 pos,
        glm::vec4 color = DEFAULT_COLOR
    );

    /// @brief Prints text to debug overlay
    /// from predefined rows.
    /// Successive characters will move rightwards.
    ///
    /// Text does not wrap.
    /// @param text Chars to print.
    /// @param row Position to start printing.
    /// @param color (Optional) Color of text.
    void printLeftAligned(
        std::string text,
        int row,
        glm::vec4 color = DEFAULT_COLOR
    );

    /// @brief Prints text to debug overlay
    /// from predefined rows.
    /// Pushes leftmost character left as 
    /// more characters printed.
    /// 
    /// Text does not wrap.
    /// @param text Chars to print.
    /// @param row Position to start printing.
    /// @param color (Optional) Color fo text.
    void printRightAligned(
        std::string text,
        int row,
        glm::vec4 color = DEFAULT_COLOR
    );

    /// @brief Flushes staged text by 
    /// renderer.print* methods.
    ///
    /// Text will not render without flushing.
    void flush();


    /// @brief Clears all text from overlay.
    ///
    /// Does not need to be flushed.
    void clearDebugText();

    /// @brief Resizes window.
    /// @param extent 
    void resize(VkExtent2D extent) {
        updateScreenSpaceUniformBuffers();
        camera3d.setSize(
            static_cast<float>(extent.width),
            static_cast<float>(extent.height)
        );
        debugOverlay.resize(extent);
    }

    /// @brief Recreates swapchain.
    void recreateSwapChain();

    /// @brief Gets GLFWwindow renderer is bound to.
    /// @return Bound window.
    GLFWwindow* getWindow() const;

    /// @brief Gets GPU Frametime
    /// @return Frametime in Milliseconds.
    double getGPUFrameTime() const;

    void setResizeCallback(ResizeCallback callback);

    void setKeyCallback(KeyCallback callback);

    void setFocusCallback(FocusCallback callback);

    void setMoveCallback(MoveCallback callback);

    bool shouldClose() const;

    /// @brief Marks window as should close
    void setShouldClose() const;

    /// @brief Polls GLFWwindow's input.
    void pollEvents() const;

    /// @brief Sets window mode of program.
    ///
    /// Accepts windowed, fullscreen, borderless.
    /// @param newMode Desired mode.
    void setMode(WindowMode newMode);

    /// @brief Gets current mode of window.
    /// @return Mode of window.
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

    std::vector<VkFramebuffer> swapChainFramebuffers;

    std::vector<std::unique_ptr<Image>> depthImages;

    std::array<
        std::unique_ptr<Buffer>,
        MAX_FRAMES_IN_FLIGHT
    > uniformBuffers;
    std::array<
        std::unique_ptr<Buffer>,
        VkContext::MAX_FRAMES_IN_FLIGHT
    > screenSpaceUniformBuffers;
    std::array<
        std::unique_ptr<Buffer>,
        VkContext::MAX_FRAMES_IN_FLIGHT
    > meshUniformBuffers;
    // Camera3dUBO (view + projection + right + up) for World3d
    // billboard sprites; layout differs from the CameraUBO sets.
    std::array<
        std::unique_ptr<Buffer>,
        VkContext::MAX_FRAMES_IN_FLIGHT
    > world3dUniformBuffers;

    double gpuFrameTime;

    void createFramebuffers();
    void cleanupFramebuffers();

    void setViewportScissor(
        VkCommandBuffer commandBuffer
    );

    void recordCommandBuffer(
        std::span<const SceneSheet> toDraw,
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
    void updateCamera3dUniformBuffer(uint32_t currentFrame);
    void updateWorld3dUniformBuffer(uint32_t currentFrame);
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

