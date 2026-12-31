#pragma once

#include <memory>
#include "Scene.h"
#include <string>
#include <types/ApplicationContext.h>
#include <renderer/Renderer.h>
#include <span>
#include <cstdint>
#include <format>
#include <iostream>
#include <sstream>

struct SceneContext {

};

class SceneManager {
public:
	SceneManager(
		ApplicationContext& appCtxt,
		Renderer& renderer
	);

	void setScene(
		Scene* scene
	);

	void update(
		float deltaTime
	);

	Scene* const getScene();
    const std::string& getName() const;
	const std::span<const uint32_t> getIds() const;

	const std::span<const SceneSheet> getToDraw();

    friend std::ostream& operator<<(
        std::ostream& os, 
        const SceneManager& sm
    ) {
		//if (const Scene* scene = sm.currentScene.get()) {
		//if (const Scene* scene = sm->currScene) {
			//return os << *scene;
		//}
		if (sm.currentScene) {
			return os << *sm.currentScene;
		}
		return os << "Null scene";
    }

private:
	Scene* currentScene = nullptr;
	ApplicationContext& appCtxt;
	Renderer& renderer;
};

template <>
struct std::formatter<SceneManager> : std::formatter<std::string> {
	auto format(const SceneManager& sm, std::format_context& ctxt) const {
		std::ostringstream oss;
		oss << sm;
		return std::formatter<std::string>::format(oss.str(), ctxt);
	}
};
