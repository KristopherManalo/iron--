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

void Application::run() {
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

	mainLoop();

    cleanup();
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
	//sampleCount = std::min(sampleCount + 1, SAMPLE_COUNT);
    if (sampleCount == SAMPLE_COUNT) {
        frameTimeSum -= frameTimes[sampleIndex].frameTime;
        sampleCount--;
    }
    //else {
    //    sampleCount++;
    //}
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
    std::cout << "Press spacebar to quit\n" << std::endl;

    bool debugWasVisible = false;
    auto previousFrame = Clock::now();

    float elapsedTime = 0.0f;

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

#ifndef NDEBUG
		if (renderer.framebufferResized) {
			//renderer.framebufferResized = false;
			//renderer.recreateSwapChain();
            std::cout << "WAS RESIZED :3" << std::endl;
		}
#endif
        renderer.drawFrame();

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
            renderer.printLeftAligned(
                "Scene: NULL",
                0
            );
            renderer.printLeftAligned(
                "Frame time: " + std::format(
                    FRAME_TIME_FORMAT_STRING, deltaTime) + " ms",
                1
            );
            renderer.printLeftAligned(
                "Avg: " + std::format(FPS_FORMAT_STRING, fps) + " fps",
                2,
                {0.0f, 0.9f, 0.0f, 1.0f}
            );
            renderer.printLeftAligned(
                "1.%L: " + std::format(FPS_FORMAT_STRING, fps99) + " fps",
                3
            );
            renderer.printLeftAligned(
                ".1%L: " + std::format(FPS_FORMAT_STRING, fps99p9) + " fps",
                4
            );

            renderer.printLeftAligned(
                "Frametime components:",
                6
            );
            auto& curr = frameTimes[samplePrev];
            renderer.printLeftAligned(
                "   Command recording " + std::format(
						FRAME_TIME_FORMAT_STRING, 
						curr.commandRecordingTime
				) + " ms",
                7
            );
            renderer.printLeftAligned(
                "   Buffer updating   " + std::format(
						FRAME_TIME_FORMAT_STRING, 
						curr.bufferUpdateTime
				) + " ms",
                8
            );
            renderer.printLeftAligned(
                "     Instance buffer updating   " + std::format(
						FRAME_TIME_FORMAT_STRING, 
					    renderer.instanceBufferUpdateTime	
				) + " ms",
                9
            );
            renderer.printLeftAligned(
                "   Queue Submitting  " + std::format(
						FRAME_TIME_FORMAT_STRING, 
						curr.queueSubmitTime
				) + " ms",
                10
            );
            renderer.printLeftAligned(
                "   Presenting        " + std::format(
						FRAME_TIME_FORMAT_STRING, 
						curr.presentTime
				) + " ms",
                11
            );
            renderer.printRightAligned(
                "Device: " + renderer.ctxt.getDeviceName(),
                //std::to_string(ren)
                //"Test: Hello World!",
                0
            );
            renderer.printRightAligned(
                "GPU Frame time: " + std::format(
                    FRAME_TIME_FORMAT_STRING, renderer.getGPUFrameTime()) + " ms",
                1
            );
//#define TEST_ALPHABET
#ifdef TEST_ALPHABET
            renderer.printRightAligned(
                "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
                3
            );
            renderer.printRightAligned(
				"abcdefghijklmnopqrstuvwxyz",
                4
            );
            renderer.printRightAligned(
				"0123456789",
                5
            );
            renderer.printRightAligned(
				"!@#$%^&*()",
                6
            );
            renderer.printRightAligned(
				",./<>?;':",
                7
            );
            renderer.printRightAligned(
				"[]\\{}|-=_+`~",
                8
            );
#endif
            renderer.flush();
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

void Application::handleKey(
    int key, 
    int scancode, 
    int action, 
    int mods) {
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        //std::cout << "Window should close" << std::endl;
        renderer.setShouldClose();
    }
    if (key == GLFW_KEY_F5 && action == GLFW_PRESS) {
        renderer.showDebug = !renderer.showDebug;
        //std::cout << "showDebug = " << renderer.showDebug << std::endl;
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

void Application::handleFocus(bool focused) {
    if (!focused) {
        std::fill(std::begin(keys), std::end(keys), false);
    }
}

void Application::handleMove(int xpos, int ypos) {
    resetKeys();
}

void Application::cleanup() {
    renderer.cleanup();
}