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

void Application::mainLoop() {
    using Clock = std::chrono::steady_clock;
    std::cout << "Press spacebar to quit\n" << std::endl;

    auto lastTime = Clock::now();
    int frameCount = 0;
    auto lastTime2 = lastTime;

    bool debugWasVisible = false;
    int fps = 0;
    while (!renderer.shouldClose()) {
        auto currentTime = Clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;

        renderer.pollEvents();
        processMovement(deltaTime);

#ifndef NDEBUG
		if (renderer.framebufferResized) {
			renderer.framebufferResized = false;
			renderer.recreateSwapChain();
            std::cout << "WAS RESIZED :3" << std::endl;
		}
#endif

        renderer.drawFrame();


        frameCount++;

        currentTime = std::chrono::steady_clock::now();
        float elapsed = std::chrono::duration<float>(
            currentTime - lastTime2
        ).count();

        if (elapsed >= 0.5f) {
            fps = static_cast<int>(frameCount / elapsed);

#ifdef IN_TITLE_SHOW_FPS
            glfwSetWindowTitle(
                renderer.getWindow(),
                std::format("{} | FPS: {}", PROGRAM_NAME, fps).c_str()
            );
#endif
            frameCount = 0;
            lastTime2 = currentTime;
        }

        if (renderer.showDebug) {
            //renderer.debugPrintLeftAligned(
            //    "Test: Hello world!",
            //    { 30.0f, 50.0f, 0.0f }
            //);
            renderer.printLeftAligned(
                std::to_string(fps) + " fps",
                //{ 30.0f, 40.0f, 0.0f },
                0,
                {0.0f, 0.9f, 0.0f, 1.0f}
            );
            renderer.printLeftAligned(
                "Test: Hello World!",
                1
            );
            renderer.printRightAligned(
                "Test: Hello World!",
                0
            );
    //        renderer.printAbsolute(
    //            "A",
				////{1000.0f, 30.0f, 0.0f}
    //            { 960.0f, 540.0f, 0.0f }
    //        );
            renderer.printRightAligned(
                "Test: Hello World!",
                1
            );
            renderer.flush();
        }
        else if (debugWasVisible) {
            renderer.clearDebugText();
        }
        debugWasVisible = renderer.showDebug;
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
    const float cameraSpeed = 2.5f * deltaTime;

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