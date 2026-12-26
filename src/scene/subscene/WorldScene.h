#pragma once
#include <scene/Scene.h>
#include <string>
#include <types/UserInput.h>
#include <scene/Camera.h>

class WorldScene : public Scene {
public:
    Camera camera = { 0.0f, 0.0f };

    WorldScene(
        std::string name
    ) : Scene(name) {
    }

    void update(float deltaTime, UserInput userIn) {
        Scene::update(deltaTime, userIn);
    }

private:
};