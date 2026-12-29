#include "SceneManager.h"
#include "Scene.h"

#include <memory>
#include <utility>
#include <string>
#include <types/UserInput.h>
#include <renderer/Renderer.h>

SceneManager::SceneManager(
    UserInput& userIn,
    Renderer& renderer
) : userIn(userIn),
    renderer(renderer){
}

void SceneManager::setScene(
    Scene* scene
) {
    currentScene = scene;
}

void SceneManager::update(
    float deltaTime,
    UserInput userIn
) {
    currentScene->update(deltaTime, userIn);
}

Scene* const SceneManager::getScene() {
    return currentScene;
}

const std::string& SceneManager::getName() const {
    return currentScene->getName();
}

const std::span<const uint32_t> SceneManager::getIds() const {
    return currentScene->getIds();
}

const std::span<const SceneSheet> SceneManager::getToDraw() {
    return currentScene->getToDraw();
}
