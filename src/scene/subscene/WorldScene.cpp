#include "WorldScene.h"

#include <iostream>
#include <string>
#include <scene/Scene.h>
#include <types/ApplicationContext.h>
#include <GLFW/glfw3.h>

WorldScene::WorldScene(
    std::string name
) : Scene(name) {
}

void WorldScene::update(
    float deltaTime, 
    ApplicationContext& appCtxt 
) {
    Scene::update(deltaTime, appCtxt);
    //if (userIn.keys[GLFW_KEY_SPACE]) {
    //    std::cout << "holding down space" << std::endl;
    //}
    //else {
    //    //Scene::toDraw[0] = { 1,{} };
    //}
    Scene::toDraw[0] = { 1,{ 0, 1 } };
    Scene::toDraw[1] = { 2,{ 0 } };
}