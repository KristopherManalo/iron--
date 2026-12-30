#include "Scene.h"
#include <scene/Scene.h>
#include <string>
#include <vector>
#include <span>
#include <cstdint>
#include <algorithm>
#include <types/UserInput.h>
#include <types/SpriteInstance.h>
#include <optional>
#include <cassert>
#include "types/SceneSheet.h"
#include <iostream>

const std::string& Scene::getName() const {
    return name;
}

void Scene::initialize() {}
void Scene::update(
    float deltaTime,
    UserInput& userIn
) {
}

void Scene::bindSheet(
    uint32_t sheetIndex
) {
    // looks for sheetIndex
    auto it = std::find_if(
        sheetCollections.begin(),
        sheetCollections.end(),
        [sheetIndex](const SheetCollection& sc) {
            return sc.sheetIndex == sheetIndex;
    });
    // if found
    if (it != sheetCollections.end()) {
        //std::cout << "did not bind sheet" << std::endl;
        return;
    }
    // else bind new id
    sheetCollections.push_back(
        SheetCollection{ 
            .sheetIndex = sheetIndex,
            .spriteInstances = {}
        }
    );
    toDraw.push_back(
        SceneSheet {
            .sheetIndex = sheetIndex,
            .collections = {},
        }
    );
}
void Scene::bindSheet(
    std::span<const uint32_t> sheetIDs
) {
    for (uint32_t id : sheetIDs) {
        bindSheet(id);
    }
}

void Scene::bindInstance(
    uint32_t sheetIndex,
    uint32_t instanceIndex
) {
    auto it = std::find_if(
        sheetCollections.begin(),
        sheetCollections.end(),
        [sheetIndex](const SheetCollection& sc) {
            return sc.sheetIndex == sheetIndex;
    });
    // if not found
    if (it == sheetCollections.end()) {
        return;
    }

    auto it2 = std::find_if(
        it->boundInstances.begin(),
        it->boundInstances.end(),
        [instanceIndex](const uint32_t& i) {
            return i == instanceIndex;
    });
    if (it2 == it->boundInstances.end()) {
        it->boundInstances.push_back(instanceIndex);
    }
}

const std::optional<uint32_t> Scene::addInstanceCollection(
    uint32_t sheetIndex,
    RenderSpace space
) {
    // looks for sheetIndex
    auto it = std::find_if(
        sheetCollections.begin(),
        sheetCollections.end(),
        [sheetIndex](const SheetCollection& sc) {
            return sc.sheetIndex == sheetIndex;
    });
    // if not found
    if (it == sheetCollections.end()) {
        return std::nullopt;
    }
    it->spriteInstances.push_back(
        SpriteInstances{
            .instances = {},
            .locations = {},
            .space = space
        }
    );
    return static_cast<uint32_t>(it->spriteInstances.size() - 2);
}

const std::optional<SpriteID> Scene::addSprite(
    uint32_t sheetIndex,
    uint32_t instanceIndex,
    SpriteInstance instance
) {
    // looks for sheetIndex
    auto it = std::find_if(
        sheetCollections.begin(),
        sheetCollections.end(),
        [sheetIndex](const SheetCollection& sc) {
            return sc.sheetIndex == sheetIndex;
    });
    if (it == sheetCollections.end()) {
        return std::nullopt;
    }
    //it->spriteInstances[instanceIndex].instances.push_back({ instance });
    uint32_t id = getID();
    uint32_t location = static_cast<uint32_t>(
        it->spriteInstances[instanceIndex].instances.size()
    );

    it->spriteInstances[instanceIndex].instances.push_back(instance);
    it->spriteInstances[instanceIndex].locations.emplace(id, location);

    return SpriteID{
        .sheetIndex = sheetIndex,
        .instanceIndex = instanceIndex,
        .sheetID = id
    };
}

bool Scene::removeSprite(
    SpriteID id
) {
    auto it = std::find_if(
        sheetCollections.begin(),
        sheetCollections.end(),
        [id](const SheetCollection& sc) {
            return sc.sheetIndex == id.sheetIndex;
    });
    if (it == sheetCollections.end()) {
        return false;
    }

    uint32_t lastIndex = static_cast<uint32_t>(
        it->spriteInstances[id.instanceIndex].locations.size() - 1
    );

    auto movedSprite = std::find_if(
        it->spriteInstances[id.instanceIndex].locations.begin(),
        it->spriteInstances[id.instanceIndex].locations.end(),
        [lastIndex](const auto& entry) {
            return entry.second == lastIndex;
        }
    );

    assert(
        movedSprite
        != it->spriteInstances[id.instanceIndex].locations.end()
    );

    it->spriteInstances[id.instanceIndex].instances.pop_back();
    it->spriteInstances[id.instanceIndex].locations.erase(id.sheetID);

    return true;
}

SpriteInstance& Scene::getSprite(
    SpriteID id
) {
    return sheetCollections[id.sheetIndex]
        .spriteInstances[id.instanceIndex]
        .instances[id.sheetID];
}

const SpriteInstance& Scene::getSprite(
    SpriteID id
) const {
    return sheetCollections[id.sheetIndex]
        .spriteInstances[id.instanceIndex]
        .instances[id.sheetID];
}

const std::vector<uint32_t> Scene::getSheets() const {
    //return ids;
    //return null;
    return {};
}

const std::span<const SceneSheet> Scene::getToDraw() const {
    return std::span<const SceneSheet>(toDraw);
}

const uint32_t Scene::getID() {
    uint32_t id = nextSpriteID;
    nextSpriteID++;
    return id;
}

const std::span<const SheetCollection> 
    Scene::getSheetCollections() const {
    return sheetCollections;
}
