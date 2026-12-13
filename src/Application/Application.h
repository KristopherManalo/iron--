#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>


#include "renderer/Renderer.h"

/// @brief Application entry point
class Application {
public:
	/// @brief Runs program
	void run();
	/// @brief 
	void cleanup();

	/// @brief Sets window icon.
	/// @param window Window of application
	/// @param iconPath Path to image file
	void setWindowIcon(
		GLFWwindow* window,
		const char* iconPath
	);
private:
	const char* PROGRAM_NAME = "iron--";
	Renderer renderer;

	bool keys[GLFW_KEY_LAST + 1] = { false };

	void mainLoop();

	void handleKey(
		int key,
		int scancode,
		int action,
		int mods);

	void resetKeys();

	void processMovement(float deltaTime);

	void handleFocus(
		bool focused
	);

	void handleMove(int xpos, int ypos);
};