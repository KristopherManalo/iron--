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
    // Collection 2 on sheet 1 is the World3d (billboard) demo
    // collection created in Application::init; draw() skips it
    // and drawWorld3d() draws it.
    Scene::toDraw[0] = { 1,{ 0, 1, 2 } };
    Scene::toDraw[1] = { 2,{ 0 } };
}