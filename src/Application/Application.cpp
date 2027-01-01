#include <iostream>
#include <format>
#include "Application.h"

#include "stb/stb_image.h"

#include "config.h"
#include <chrono>
#include <cstdio>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <iterator>
#include <string>
#include <chrono>
#include <vulkan/vk_enum_string_helper.h>
#include "scene/SceneManager.h"
#include <cstdint>
#include <array>
#include <cmath>
#include <ratio>
#include <renderer/Renderer.h>
#include <vulkan/vulkan_core.h>
#include <types/SceneSheet.h>
#include <vector>
#include <types/SpriteInstance.h>
#include <types/MeshVertex.h>
#include <types/MeshInstance.h>
#include <optional>
#include <scene/subscene/WorldScene.h>
#include <glm/fwd.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

Application::Application() 
    : currScene(appCtxt, renderer) {
}

void Application::init() {
#ifndef NDEBUG
    std::cout << "Hello world\n";
#endif
    renderer.initialize(PROGRAM_NAME);
    setWindowIcon(renderer.getWindow(), "assets/mambo.png");

    renderer.setResizeCallback([this](int width, int height) {
        resetKeys();
    });

    renderer.setKeyCallback([this](int key, int scancode, int action, int mods) {
        handleKey(key, scancode, action, mods);
    });

    renderer.setFocusCallback([this](bool focused) {
        handleFocus(focused);
    });

    renderer.setMoveCallback([this](int xpos, int ypos) {
        handleMove(xpos, ypos);
    });

    //std::unique_ptr<Scene> ws;
    //ws = std::make_unique<WorldScene>(
    //    "Test Scene"
    //);
    scenes.push_back(std::make_unique<WorldScene>("Test Scene"));

    currScene.setScene(scenes[0].get());
    std::cout << "Curr scene: " << currScene << std::endl;
}

void Application::run() {
    mainLoop();

    cleanup();
}

void Application::cleanup() {
    for (auto& scene : scenes) {
        //scene.get().~Scene();
        scene.get()->~Scene();
    }
    renderer.cleanup();
}


void Application::setWindowIcon(
    GLFWwindow* window,
    const char* iconPath
) {
    GLFWimage images[1]{};
    int channels;

    //std::cout << "Working directory: " << std::filesystem::current_path() << "\n";
    images[0].pixels
        = stbi_load(
            iconPath,
            &images[0].width,
            &images[0].height,
            &channels,
            STBI_rgb_alpha
        );
    if (!images[0].pixels) {
        std::cerr << "Failed to load sprite" << std::endl;
        printf("stbi_load failed: %s\n", stbi_failure_reason());
        stbi_image_free(images[0].pixels);
        return;
    }

    if (images[0].pixels) {
        glfwSetWindowIcon(renderer.getWindow(), 1, images);
        stbi_image_free(images[0].pixels);
    }
}


void Application::recordFrame(float frameTime) {
    auto now = std::chrono::steady_clock::now();

    // Removes expired data
    while (sampleCount > 0) {
        size_t oldestIndex =
            (sampleIndex + SAMPLE_COUNT - sampleCount) % SAMPLE_COUNT;
        if (now - frameTimes[oldestIndex].timestamp <= SAMPLE_WINDOW) {
            break;
        }

        frameTimeSum -= frameTimes[oldestIndex].frameTime;
        sampleCount--;
    }
    if (sampleCount == SAMPLE_COUNT) {
        frameTimeSum -= frameTimes[sampleIndex].frameTime;
        sampleCount--;
    }
    frameTimes[sampleIndex] = { 
        .timestamp = now, 
        .frameTime = frameTime,
        .commandRecordingTime = renderer.commandRecordingTime,
        .bufferUpdateTime = renderer.bufferUpdateTime,
        .queueSubmitTime = renderer.queueSubmitTime,
        .presentTime = renderer.presentTime
    };
    frameTimeSum += frameTime;
    samplePrev = sampleIndex;
    sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;
    sampleCount++;
}

void Application::calculateStats() {
    std::array<float, SAMPLE_COUNT> samples{};

    for (size_t i = 0; i < sampleCount; ++i) {
        size_t index = (sampleIndex + SAMPLE_COUNT - sampleCount + i) % SAMPLE_COUNT;

        samples[i] = frameTimes[index].frameTime;
    }

    fps = 1000.0f * sampleCount / frameTimeSum;

    std::sort(samples.begin(), samples.begin() + sampleCount);

    float p99 = samples[
        static_cast<size_t>(std::ceil(sampleCount * 0.99f)) - 1
    ];

    fps99 = 1000.0f / p99;

    float p99p9 = samples[
        static_cast<size_t>(std::ceil(sampleCount * 0.999f)) - 1
    ];

    fps99p9 = 1000.0f / p99p9;
}

void Application::mainLoop() {
    using Clock = std::chrono::steady_clock;
    printHelp();

    bool debugWasVisible = false;
    auto previousFrame = Clock::now();

    float elapsedTime = 0.0f;

    const std::string testPath = "assets/sprites/test.png";
	const std::vector<SpriteUV> atlasSprites = {
        { { 0.02f, 0.02f },{ 0.48f, 0.48f } },
        { { 0.52f, 0.02f },{ 0.98f, 0.48f } },
        { { 0.02f, 0.52f },{ 0.48f, 0.98f } },
        { { 0.52f, 0.52f },{ 0.98f, 0.98f } }
	};
    uint32_t testSheetIndex = renderer.loadSpriteSheet(
        testPath,
        atlasSprites,
        //1'000'000
        1'000
    );
    std::optional<uint32_t> testInstance1 = renderer.addInstanceCollection(
        testSheetIndex,
        RenderSpace::World
    );

    const std::string mamboPath = "assets/mambo.png";
	const std::vector<SpriteUV> mamboUV = { 
		{ { 0.0f, 0.0f },{ 1.0f, 1.0f } }
	};
    uint32_t mamboIndex = renderer.loadSpriteSheet(
        mamboPath,
        mamboUV
    );
    std::optional<uint32_t> mamboInstance1 = renderer.addInstanceCollection(
        mamboIndex,
        RenderSpace::World
    );
	constexpr uint32_t columns = 20;
	constexpr uint32_t rows = 20;
	constexpr float spacing = 0.5;

	const std::vector<glm::vec4> tints = {
		{ 1.0f, 0.5f, 0.5f, 1.0f }, // Pink
		{ 0.5f, 1.0f, 0.5f, 1.0f }, // Green
		{ 0.5f, 0.5f, 1.0f, 1.0f }, // Blue
		{ 1.0f, 1.0f, 0.5f, 1.0f }, // Yellow
		{ 1.0f, 0.5f, 1.0f, 1.0f }, // Purple
		{ 0.5f, 1.0f, 1.0f, 1.0f }, // Cyan
	};

	for (uint32_t y = 0; y < rows; ++y) {
		for (uint32_t x = 0; x < columns; ++x) {
			uint32_t index = y * columns + x;

			glm::vec4 tint = index < 4
				? glm::vec4(1.0f)
				: tints[(static_cast<unsigned long long>(index) - 4) % tints.size()];

			renderer.addSprite(
				testSheetIndex,
				*testInstance1,
				{
					{ 4.0f + x * spacing, 1.0f + y * spacing, 0.5f },
					{ spacing, spacing },
					0.0f,
					tint,
					index % 4
				}
			);
		}
	}
    std::optional<uint32_t> testInstance2 = renderer.addInstanceCollection(
        testSheetIndex,
        RenderSpace::World
    );
	for (uint32_t y = 0; y < rows; ++y) {
		for (uint32_t x = 0; x < columns; ++x) {
			uint32_t index = y * columns + x;

			glm::vec4 tint = index < 4
				? glm::vec4(1.0f)
				: tints[(static_cast<unsigned long long>(index) - 4) % tints.size()];

			renderer.addSprite(
				testSheetIndex,
				*testInstance2,
				{
					{ 10.0f + x * spacing, 9.0f + y * spacing, 0.5f },
                    { spacing, spacing },
					0.0f,
					tint,
					index % 4
				}
			);
		}
	}

    renderer.addSprite(
        mamboIndex,
        *mamboInstance1,
        {
            { 7.0f, 7.0f, 0.5 },
            { 1.0f, 1.0f },
            0.0f,
            { 1.0f, 1.0f, 1.0f, 1.0f },
            0
        }
    );

    // World3d (billboard) sprites in 3D space around the cube at
    // the origin, driven by Camera3d. scale is in world units.
    // One in front of the cube, one behind it (occluded by the
    // cube via the depth test), one off to the side.
    std::optional<uint32_t> testWorld3d = renderer.addInstanceCollection(
        testSheetIndex,
        RenderSpace::World3d
    );
    if (testWorld3d) {
        renderer.addSprite(
            testSheetIndex,
            *testWorld3d,
            {
                { 0.0f, 0.0f, 1.5f },
                { 1.0f, 1.0f },
                0.0f,
                { 1.0f, 0.5f, 0.5f, 1.0f },
                0
            }
        );
        renderer.addSprite(
            testSheetIndex,
            *testWorld3d,
            {
                { 0.0f, 0.0f, -1.5f },
                { 1.0f, 1.0f },
                0.0f,
                { 0.5f, 1.0f, 0.5f, 1.0f },
                1
            }
        );
        renderer.addSprite(
            testSheetIndex,
            *testWorld3d,
            {
                { 2.5f, 1.0f, 0.0f },
                { 1.0f, 1.0f },
                glm::radians(30.0f),
                { 0.5f, 0.5f, 1.0f, 1.0f },
                2
            }
        );
    }
    std::vector<SceneSheet> sceneSheets{
        { testSheetIndex, { *testInstance1, *testInstance2 } },
        //{ testSheetIndex, { *testInstance1 } },
        { mamboIndex, { *mamboInstance1 } }
    };

    scenes[0]->bindSheet(
        std::array<const uint32_t,2>{
            { testSheetIndex, mamboIndex }
        }
    );

    // 3D demo: one unit cube (24 vertices, 36 indices), instanced
    // several times with model matrices + tints. Drawn by
    // MeshRenderer under Camera3d; the 2D sprites above still
    // render on top.
    const std::vector<MeshVertex> cubeVertices = {
        // Front (z = +0.5), normal (0, 0, 1)
        { { -0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f } },
        { {  0.5f, -0.5f,  0.5f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f } },
        { {  0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 1.0f } },
        { { -0.5f,  0.5f,  0.5f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f } },
        // Back (z = -0.5), normal (0, 0, -1)
        { {  0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f } },
        { { -0.5f, -0.5f, -0.5f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 0.0f } },
        { { -0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f, -1.0f }, { 1.0f, 1.0f } },
        { {  0.5f,  0.5f, -0.5f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f } },
        // Right (x = +0.5), normal (1, 0, 0)
        { {  0.5f, -0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f } },
        { {  0.5f, -0.5f,  0.5f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f } },
        { {  0.5f,  0.5f,  0.5f }, { 1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f } },
        { {  0.5f,  0.5f, -0.5f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f } },
        // Left (x = -0.5), normal (-1, 0, 0)
        { { -0.5f, -0.5f,  0.5f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f } },
        { { -0.5f, -0.5f, -0.5f }, { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f } },
        { { -0.5f,  0.5f, -0.5f }, { -1.0f, 0.0f, 0.0f }, { 1.0f, 1.0f } },
        { { -0.5f,  0.5f,  0.5f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f } },
        // Top (y = +0.5), normal (0, 1, 0)
        { { -0.5f,  0.5f,  0.5f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f } },
        { {  0.5f,  0.5f,  0.5f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 0.0f } },
        { {  0.5f,  0.5f, -0.5f }, { 0.0f, 1.0f, 0.0f }, { 1.0f, 1.0f } },
        { { -0.5f,  0.5f, -0.5f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 1.0f } },
        // Bottom (y = -0.5), normal (0, -1, 0)
        { { -0.5f, -0.5f, -0.5f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f } },
        { {  0.5f, -0.5f, -0.5f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f } },
        { {  0.5f, -0.5f,  0.5f }, { 0.0f, -1.0f, 0.0f }, { 1.0f, 1.0f } },
        { { -0.5f, -0.5f,  0.5f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f } },
    };
    const std::vector<uint32_t> cubeIndices = {
        0, 1, 2, 0, 2, 3,
        4, 5, 6, 4, 6, 7,
        // Right/left are wound in reverse (8,10,9 / 12,14,13)
        // so their cross product points outward (+x / -x).
        8, 10, 9, 8, 11, 10,
        12, 14, 13, 12, 15, 14,
        16, 17, 18, 16, 18, 19,
        20, 21, 22, 20, 22, 23,
    };
    uint32_t cubeIndex = renderer.loadMesh(cubeVertices, cubeIndices);
    std::optional<uint32_t> cubeCollection =
        renderer.addMeshInstanceCollection(cubeIndex);

    if (cubeCollection) {
        const std::vector<MeshInstance> cubeInstances = {
            { glm::mat4(1.0f), { 1.0f, 1.0f, 1.0f, 1.0f } },
            { glm::translate(glm::mat4(1.0f), { 1.5f, 0.0f, 0.0f }),
              { 1.0f, 0.5f, 0.5f, 1.0f } },
            { glm::translate(glm::mat4(1.0f), { -1.5f, 0.5f, -1.0f }),
              { 0.5f, 1.0f, 0.5f, 1.0f } },
            { glm::translate(glm::mat4(1.0f), { 0.0f, 1.5f, -2.0f })
                  * glm::scale(glm::mat4(1.0f), { 0.5f, 0.5f, 0.5f }),
              { 0.5f, 0.5f, 1.0f, 1.0f } },
            { glm::translate(glm::mat4(1.0f), { 0.0f, -1.0f, -1.0f })
                  * glm::rotate(glm::mat4(1.0f),
                      glm::radians(45.0f),
                      glm::vec3(0.0f, 1.0f, 0.0f)),
              { 1.0f, 1.0f, 0.5f, 1.0f } },
        };
        for (const auto& instance : cubeInstances) {
            renderer.addMesh(cubeIndex, *cubeCollection, instance);
        }
    }

    while (!renderer.shouldClose()) {
        //auto currentTime = Clock::now();
        auto currentFrame = Clock::now();
        float deltaTime = std::chrono::duration<float, std::milli>(
            currentFrame - previousFrame
        ).count();
        recordFrame(deltaTime);
        previousFrame = currentFrame;

        renderer.pollEvents();
        processMovement(deltaTime);
        processCamera3dMovement(deltaTime);
        currScene.update(deltaTime);

#ifndef NDEBUG
        if (renderer.framebufferResized) {
            //renderer.framebufferResized = false;
            //renderer.recreateSwapChain();
            std::cout << "WAS RESIZED :3" << std::endl;
        }
#endif
        //renderer.drawFrame(sceneSheets);
        renderer.drawFrame(currScene.getToDraw());
        //renderer.drawFrame(std::array<SceneSheet, 1>({ 2,{ 0 } }));

        if (elapsedTime > 50.0f) {
            calculateStats();
            elapsedTime = 0.0f;
        

        constexpr auto FPS_FORMAT_STRING = "{:.2f}";
        constexpr auto FRAME_TIME_FORMAT_STRING = "{:.4f}";
#ifdef IN_TITLE_SHOW_FPS
            glfwSetWindowTitle(
                renderer.getWindow(),
                std::format("{} | FPS: {:.2f}", PROGRAM_NAME, fps).c_str()
            );
#endif
        if (renderer.showDebug) {
            printDebugInfo(deltaTime);
        }
        else if (debugWasVisible) {
            renderer.clearDebugText();
        }
        debugWasVisible = renderer.showDebug;
        }
        else {
            elapsedTime += deltaTime;
        }
    }
}

void Application::printDebugInfo(float deltaTime) {
    constexpr auto FPS_FORMAT_STRING = "{:.2f}";
    constexpr auto FRAME_TIME_FORMAT_STRING = "{:.4f}";

    uint32_t version = APP_VERSION;
    renderer.printLeftAligned(
        //"Scene: NULL", 
        std::format("iron-- renderer v{}.{}.{}",
            VK_API_VERSION_MAJOR(version),
            VK_API_VERSION_MINOR(version),
            VK_API_VERSION_PATCH(version)
        ),
        0
    );

    renderer.printLeftAligned(
        std::format("Scene: {}",
            currScene
        ),
        1
    );

    renderer.printLeftAligned(
        "Frame time: " + std::format(
            FRAME_TIME_FORMAT_STRING, deltaTime) + " ms", 
        2
    );
    renderer.printLeftAligned(
        "Avg: " + std::format(FPS_FORMAT_STRING, fps) + " fps", 
        3,
        {0.0f, 0.9f, 0.0f, 1.0f}
    );
    renderer.printLeftAligned(
        "1.%L: " + std::format(FPS_FORMAT_STRING, fps99) + " fps", 
        4
    );
    renderer.printLeftAligned(
        ".1%L: " + std::format(FPS_FORMAT_STRING, fps99p9) + " fps", 
        5
    );

    renderer.printLeftAligned("Frametime components:", 6);
    auto& curr = frameTimes[samplePrev];
    renderer.printLeftAligned(
        "   Command recording " + std::format(
            FRAME_TIME_FORMAT_STRING, curr.commandRecordingTime) + " ms", 7
    );
    renderer.printLeftAligned(
        "   Buffer updating   " + std::format(
            FRAME_TIME_FORMAT_STRING, curr.bufferUpdateTime) + " ms", 8
    );
    renderer.printLeftAligned(
        "     Instance buffer updating   " + std::format(
            FRAME_TIME_FORMAT_STRING, renderer.instanceBufferUpdateTime) +
            " ms", 9
    );
    renderer.printLeftAligned(
        "   Queue Submitting  " + std::format(
            FRAME_TIME_FORMAT_STRING, curr.queueSubmitTime) + " ms", 10
    );
    renderer.printLeftAligned(
        "   Presenting        " + std::format(
            FRAME_TIME_FORMAT_STRING, curr.presentTime) + " ms", 11
    );

    renderer.printRightAligned(
        "Device: " + renderer.ctxt.getDeviceName(), 0
    );
    renderer.printRightAligned(
        "GPU Frame time: " + std::format(
            FRAME_TIME_FORMAT_STRING, renderer.getGPUFrameTime()) + " ms", 
        2
    );
    renderer.printRightAligned(
        std::format("VSync: {}", renderer.VSyncOn), 3
    );
    renderer.printRightAligned(
        std::string{ to_string(renderer.getMode()) }, 4
    );
#ifdef TEST_ALPHABET
#define ALPHABET_START 5
    renderer.printRightAligned("ABCDEFGHIJKLMNOPQRSTUVWXYZ", ALPHABET_START);
    renderer.printRightAligned("abcdefghijklmnopqrstuvwxyz", ALPHABET_START + 1);
    renderer.printRightAligned("0123456789", ALPHABET_START + 2);
    renderer.printRightAligned("!@#$%^&*()", ALPHABET_START + 3);
    renderer.printRightAligned(",./<>?;':", ALPHABET_START + 4);
    renderer.printRightAligned("[]\\{}|-=_+`~", ALPHABET_START + 5);
#endif
    renderer.flush();
}

void Application::handleKey(
    int key,
    int scancode,
    int action,
    int mods) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        renderer.setShouldClose();
    }
    if (key == GLFW_KEY_F5 && action == GLFW_PRESS) {
        renderer.showDebug = !renderer.showDebug;
    }
    // Switch on/off vsync mode
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
        toggleVSync();
    }
    if (key == GLFW_KEY_8 && action == GLFW_PRESS) {
        setWindowed();
    }
    if (key == GLFW_KEY_9 && action == GLFW_PRESS) {
        setBorderless();
    }
    if (key == GLFW_KEY_0 && action == GLFW_PRESS) {
#ifdef FULLSCREEN_DISABLE
        setFullscreen();
#else
        std::cout << "Fullscreen disabled" << std::endl;
#endif
    }
    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS) {
        bool alt_held = keys[GLFW_KEY_RIGHT_ALT] || keys[GLFW_KEY_LEFT_ALT]
            || (glfwGetKey(renderer.getWindow(), GLFW_KEY_RIGHT_ALT) == GLFW_PRESS)
            || (glfwGetKey(renderer.getWindow(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS);
        if (alt_held) {
            toggleWindowMode();
        }
    }
    if (key == GLFW_KEY_H && action == GLFW_PRESS) {
        printHelp();
    }

    if (key >= 0 && key <= GLFW_KEY_LAST) {
        if (action == GLFW_PRESS) {
            keys[key] = true;
        }
        else if (action == GLFW_RELEASE) {
            keys[key] = false;
        }
    }
}

void Application::toggleVSync() {
#ifndef NDEBUG
    std::cout << "Hello :3" << std::endl;
#endif
    renderer.VSyncOn = !renderer.VSyncOn;
    renderer.ctxt.setPresentMode(
        renderer.VSyncOn
            ? VK_PRESENT_MODE_FIFO_KHR
            : VK_PRESENT_MODE_IMMEDIATE_KHR
    );
#ifndef NDEBUG
    std::cout << string_VkPresentModeKHR(renderer.ctxt.getPresentMode()) << std::endl;
#endif
    renderer.recreateSwapChain();
}

void Application::toggleWindowMode() {
    switch (renderer.getMode()) {
    case WindowMode::windowed:
        renderer.setMode(borderless);
        break;
    default:
        renderer.setMode(windowed);
        break;
    }
}

void Application::setWindowed() { renderer.setMode(windowed); }
void Application::setBorderless() { renderer.setMode(borderless); }
void Application::setFullscreen() { renderer.setMode(fullscreen); }

void Application::resetKeys() {
    std::fill(std::begin(keys), std::end(keys), false);
}

void Application::processMovement(float deltaTime) {
    const float cameraSpeed = 0.0025f * deltaTime;

    if (keys[GLFW_KEY_W]) {
        renderer.camera.position.y += cameraSpeed;
    }
    if (keys[GLFW_KEY_S]) {
        renderer.camera.position.y -= cameraSpeed;
    }
    if (keys[GLFW_KEY_A]) {
        renderer.camera.position.x += cameraSpeed;
    }
    if (keys[GLFW_KEY_D]) {
        renderer.camera.position.x -= cameraSpeed;
    }
}

void Application::processCamera3dMovement(float deltaTime) {
    const float moveSpeed = 0.005f * deltaTime;
    const float rotationSpeed = 0.001f * deltaTime;

    if (keys[GLFW_KEY_LEFT]) {
        renderer.camera3d.yaw += rotationSpeed;
    }
    if (keys[GLFW_KEY_RIGHT]) {
        renderer.camera3d.yaw -= rotationSpeed;
    }
    if (keys[GLFW_KEY_UP]) {
        renderer.camera3d.pitch += rotationSpeed;
    }
    if (keys[GLFW_KEY_DOWN]) {
        renderer.camera3d.pitch -= rotationSpeed;
    }

    if (keys[GLFW_KEY_I]) {
        renderer.camera3d.position +=
            renderer.camera3d.getForward() * moveSpeed;
    }
    if (keys[GLFW_KEY_K]) {
        renderer.camera3d.position -=
            renderer.camera3d.getForward() * moveSpeed;
    }
    if (keys[GLFW_KEY_J]) {
        renderer.camera3d.position -=
            renderer.camera3d.getRight() * moveSpeed;
    }
    if (keys[GLFW_KEY_L]) {
        renderer.camera3d.position +=
            renderer.camera3d.getRight() * moveSpeed;
    }
    if (keys[GLFW_KEY_U]) {
        renderer.camera3d.position +=
            renderer.camera3d.getUp() * moveSpeed;
    }
    if (keys[GLFW_KEY_O]) {
        renderer.camera3d.position -=
            renderer.camera3d.getUp() * moveSpeed;
    }
}

void Application::handleFocus(bool focused) {
    if (!focused) {
        std::fill(std::begin(keys), std::end(keys), false);
    }
}

void Application::handleMove(int xpos, int ypos) {
    resetKeys();
}

void Application::printHelp() {
    std::cout << "Press escape to quit" << std::endl;

    std::cout << "Press 8 to switch windowed" << std::endl;
    std::cout << "Press 9 to switch borderless" << std::endl;
    std::cout << "Press 0 to switch fullscreen" << std::endl;
    std::cout << "Press 1 to toggle VSync" << std::endl;

    std::cout << "Press f5 to show stats" << std::endl;
    std::cout << "Press h to print help" << std::endl;

    std::cout << "WASD moves the 2D camera" << std::endl;
    std::cout << "Arrow keys rotate the 3D camera (yaw/pitch)" << std::endl;
    std::cout << "I/K move the 3D camera forward/back, J/L strafe, U/O up/down"
        << std::endl;

    std::cout << std::endl;
}
