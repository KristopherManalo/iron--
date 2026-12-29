#include <scene/Scene.h>
#include <string>
#include <vector>
#include <span>
#include <cstdint>
#include <algorithm>
#include <types/UserInput.h>

const std::string& Scene::getName() const {
    return name;
}

void Scene::initialize() {}
void Scene::update(
    float deltaTime,
    UserInput userIn
) {}

void Scene::bindSheet(
    uint32_t sheetID
) {
    auto itr = std::find(ids.begin(), ids.end(), sheetID);
    if (itr != ids.end()) {
        return;
    }
    ids.push_back(sheetID);
    toDraw.push_back({ sheetID,{} });
}

void Scene::bindSheets(
    std::span<const uint32_t> sheetIDs
) {
    for (uint32_t id : sheetIDs) {
        bindSheet(id);
    }
}

const std::span<const uint32_t> Scene::getIds() const {
    return std::span<const uint32_t>(ids);
}

const std::vector<uint32_t> Scene::getSheets() const {
    return ids;
}

const std::span<const SceneSheet> Scene::getToDraw() const {
    return std::span<const SceneSheet>(toDraw);
}
