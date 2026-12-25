#pragma once

#include <memory>
#include "Scene.h"
#include <string>


class SceneManager {
public:

	std::unique_ptr<Scene> setScene(
		std::unique_ptr<Scene> scene, 
		SceneContext& context
	);


	void update(
		float deltaTime
	);

    const std::string& getName() const;
private:
	std::unique_ptr<Scene> currentScene;
};