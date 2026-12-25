#include <scene/Scene.h>
#include <string>
#include <vector>
#include <span>
#include <cstdint>
#include <algorithm>

const std::string& Scene::getName() const {
    return name;
}

void Scene::initialize() {}
void Scene::update(float deltaTime) {}

void Scene::bindSheet(uint32_t sheetID) {
    auto itr = std::find(ids.begin(), ids.end(), sheetID);
    if (itr != ids.end()) {
        return;
    }
    ids.push_back(sheetID);
}

void Scene::bindSheets(std::span<const uint32_t> sheetIDs) {
    for (uint32_t id : sheetIDs) {
        bindSheet(id);
    }
}

const std::vector<uint32_t> Scene::getSheets() const {
    return ids;
}
