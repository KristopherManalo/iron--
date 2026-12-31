#pragma once
#include <scene/Scene.h>
#include <string>
#include <types/ApplicationContext.h>
#include <scene/Camera.h>

class WorldScene : public Scene {
public:
    Camera camera = { 0.0f, 0.0f };

    WorldScene(
        std::string name
    );

    void update(
        float deltaTime, 
        ApplicationContext& appCtxt 
    ) override;


private:
};