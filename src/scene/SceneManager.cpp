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

std::unique_ptr<Scene> SceneManager::setScene(
    std::unique_ptr<Scene> scene
) {
    std::unique_ptr<Scene> oldScene = std::move(currentScene);
    currentScene = std::move(scene);
    return oldScene;
}

void SceneManager::update(
    float deltaTime
) {
    
}

const std::string& SceneManager::getName() const {
    return currentScene->getName();
}

const std::span<const uint32_t> SceneManager::getIds() const {
    return currentScene->getIds();
}
