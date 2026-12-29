#include "WorldScene.h"

#include <iostream>

WorldScene::WorldScene(
    std::string name
) : Scene(name) {
}

void WorldScene::update(
    float deltaTime, 
    UserInput userIn
) {
    Scene::update(deltaTime, userIn);
    //if (!userIn.keys[GLFW_KEY_BACKSPACE]) {
    //}
    //else {
    //    std::cout << "holding down space" << std::endl;
    //    Scene::toDraw[0] = { 1,{} };
    //}
    Scene::toDraw[0] = { 1,{ 0, 1 } };
    Scene::toDraw[1] = { 2,{ 0 } };
}