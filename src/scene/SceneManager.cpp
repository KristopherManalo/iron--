#include "SceneManager.h"
#include "Scene.h"

#include <memory>
#include <utility>
#include <string>
#include <types/UserInput.h>
#include <renderer/Renderer.h>
#include <cstdint>
#include <GLFW/glfw3.h>
#include <types/SceneSheet.h>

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
    float deltaTime
) {
    currentScene->update(deltaTime, userIn);
    auto toDraw = currentScene->getToDraw();
    auto batch = renderer.spriteRenderer.getBatch(toDraw[0].sheetIndex, toDraw[0].collections[0]);

    if (userIn.keys[GLFW_KEY_SPACE]) {
        //((batch[0].instances[0].spriteIndex++) % 4);
        batch[0].instances[0].spriteIndex = 1;
    }
}

Scene* const SceneManager::getScene() {
    return currentScene;
}

const std::string& SceneManager::getName() const {
    return currentScene->getName();
}

/*const std::span<const uint32_t> SceneManager::getIds() const {
    return currentScene->getIds();
}*/

const std::span<const SceneSheet> SceneManager::getToDraw() {
    return currentScene->getToDraw();
}
