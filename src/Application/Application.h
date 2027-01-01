#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <chrono>

#include "renderer/Renderer.h"
#include "types/ApplicationContext.h"
#include "scene/SceneManager.h"
#include <vector>
#include <scene/Scene.h>
#include <array>
#include <memory>

/// @brief Application entry point
class Application {
public:
	Application();

	/// @brief Initializes resources.
	void init();
	/// @brief Runs program.
	void run();
	/// @brief Cleans up any resources;
	void cleanup();

	/// @brief Sets window icon.
	/// @param window Window of application
	/// @param iconPath Path to image file
	void setWindowIcon(
		GLFWwindow* window,
		const char* iconPath
	);

	void recordFrame(float frameTime);
	void calculateStats();
private:
	const char* PROGRAM_NAME = "iron--";
	Renderer renderer;
	std::array<bool, GLFW_KEY_LAST + 1> keys{ false };
	ApplicationContext appCtxt{
		keys
	};
	SceneManager currScene;

	//std::vector<Scene> scenes;
	std::vector<std::unique_ptr<Scene>> scenes;

	struct FrameSample {
		std::chrono::steady_clock::time_point timestamp;

		float frameTime;
		float commandRecordingTime;
		float bufferUpdateTime;
		float queueSubmitTime;
		float presentTime;

		float gpuFrameTime;
	};
	static constexpr auto SAMPLE_WINDOW = std::chrono::seconds(1);
    static constexpr size_t SAMPLE_COUNT = 5000;
    std::array<FrameSample, SAMPLE_COUNT> frameTimes{};
    size_t sampleIndex = 0;
	size_t samplePrev = 0;
    size_t sampleCount = 0;

    float fps = 0;
    float fps99 = 0;
    float fps99p9 = 0;
	double frameTimeSum = 0.0;

	//bool keys[GLFW_KEY_LAST + 1] = { false };

	void mainLoop();

	void printDebugInfo(float deltaTime);

	void handleKey(
		int key,
		int scancode,
		int action,
		int mods);

	void toggleVSync();

	void toggleWindowMode();

	void setWindowed();
	void setBorderless();
	void setFullscreen();

	void resetKeys();

	void processMovement(float deltaTime);

	void processCamera3dMovement(float deltaTime);

	void handleFocus(
		bool focused
	);

	void handleMove(int xpos, int ypos);

	void printHelp();
};