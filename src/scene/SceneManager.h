#pragma once

#include <memory>
#include "Scene.h"
#include <string>
#include <types/UserInput.h>
#include <renderer/Renderer.h>

struct SceneContext {

};

class SceneManager {
public:
	SceneManager(
		UserInput& userIn,
		Renderer& renderer
	);

	std::unique_ptr<Scene> setScene(
		std::unique_ptr<Scene> scene
		//SceneContext& context
	);


	void update(
		float deltaTime
	);

    const std::string& getName() const;
private:
	std::unique_ptr<Scene> currentScene;
	UserInput &userIn;
	Renderer& renderer;
};