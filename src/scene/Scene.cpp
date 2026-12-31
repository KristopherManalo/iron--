#include <scene/Scene.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include <types/SceneSheet.h>
#include <types/SpriteInstance.h>
#include <types/ApplicationContext.h>

namespace {

// Finds the collection for a sheet, or returns end() if the
// sheet has not been bound. All callers keep the same linear
// search they previously did inline.
auto findSheetCollection(
    std::vector<SheetCollection>& collections,
    uint32_t sheetIndex
) {
    return std::find_if(
        collections.begin(),
        collections.end(),
        [sheetIndex](const SheetCollection& collection) {
            return collection.sheetIndex == sheetIndex;
        }
    );
}

} // namespace

const std::string& Scene::getName() const {
    return name;
}

void Scene::initialize() {
}

void Scene::update(
    float deltaTime,
    ApplicationContext& appCtxt 
) {
    (void)deltaTime;
    (void)appCtxt;
}

void Scene::bindSheet(
    uint32_t sheetIndex
) {
    // Already bound: binding again is a no-op.
    if (findSheetCollection(sheetCollections, sheetIndex)
        != sheetCollections.end()) {
        return;
    }

    sheetCollections.push_back(
        SheetCollection{
            .sheetIndex = sheetIndex,
            .spriteInstances = {}
        }
    );
    toDraw.push_back(
        SceneSheet{
            .sheetIndex = sheetIndex,
            .collections = {}
        }
    );
}

void Scene::bindSheet(
    std::span<const uint32_t> sheetIndexes
) {
    for (uint32_t sheetIndex : sheetIndexes) {
        bindSheet(sheetIndex);
    }
}

void Scene::bindInstance(
    uint32_t sheetIndex,
    uint32_t instanceIndex
) {
    auto sheet = findSheetCollection(sheetCollections, sheetIndex);
    if (sheet == sheetCollections.end()) {
        return;
    }

    // Already bound: binding again is a no-op.
    if (std::find(
            sheet->boundInstances.begin(),
            sheet->boundInstances.end(),
            instanceIndex
        ) == sheet->boundInstances.end()) {
        sheet->boundInstances.push_back(instanceIndex);
    }
}

const std::optional<uint32_t> Scene::addInstanceCollection(
    uint32_t sheetIndex,
    RenderSpace space
) {
    auto sheet = findSheetCollection(sheetCollections, sheetIndex);
    if (sheet == sheetCollections.end()) {
        return std::nullopt;
    }

    sheet->spriteInstances.push_back(
        SpriteInstances{
            .instances = {},
            .locations = {},
            .locationToId = {},
            .space = space
        }
    );

    // Index of the collection just added.
    return static_cast<uint32_t>(sheet->spriteInstances.size() - 1);
}

const std::optional<SpriteID> Scene::addSprite(
    uint32_t sheetIndex,
    uint32_t instanceIndex,
    SpriteInstance instance
) {
    auto sheet = findSheetCollection(sheetCollections, sheetIndex);
    if (sheet == sheetCollections.end()) {
        return std::nullopt;
    }

    auto& collection = sheet->spriteInstances[instanceIndex];
    uint32_t id = getID();
    uint32_t location = static_cast<uint32_t>(collection.instances.size());

    collection.instances.push_back(instance);
    collection.locations.emplace(id, location);
    collection.locationToId.emplace(location, id);

    return SpriteID{
        .sheetIndex = sheetIndex,
        .instanceIndex = instanceIndex,
        .sheetID = id
    };
}

bool Scene::removeSprite(
    SpriteID id
) {
    auto sheet = findSheetCollection(sheetCollections, id.sheetIndex);
    if (sheet == sheetCollections.end()
        || id.instanceIndex >= sheet->spriteInstances.size()) {
        return false;
    }

    auto& collection = sheet->spriteInstances[id.instanceIndex];

    // Unknown ID (including on an empty collection): nothing to remove.
    auto locationIt = collection.locations.find(id.sheetID);
    if (locationIt == collection.locations.end()) {
        return false;
    }
    uint32_t location = locationIt->second;
    uint32_t lastIndex = static_cast<uint32_t>(collection.instances.size() - 1);

    if (location != lastIndex) {
        // O(1) lookup via the reverse map, instead of scanning
        // every location entry for the one occupying lastIndex.
        auto movedIt = collection.locationToId.find(lastIndex);
        assert(movedIt != collection.locationToId.end());
        uint32_t movedId = movedIt->second;

        // The last sprite takes the deleted sprite's position.
        collection.instances[location]
            = std::move(collection.instances[lastIndex]);

        // Update the moved sprite's location in both maps.
        collection.locations[movedId] = location;
        collection.locationToId[location] = movedId;
        collection.locationToId.erase(lastIndex);
    } else {
        collection.locationToId.erase(location);
    }

    collection.instances.pop_back();
    collection.locations.erase(id.sheetID);

    return true;
}

SpriteInstance& Scene::getSprite(
    SpriteID id
) {
    auto& collection = sheetCollections[id.sheetIndex]
        .spriteInstances[id.instanceIndex];
    return collection.instances[id.sheetID];
}

const SpriteInstance& Scene::getSprite(
    SpriteID id
) const {
    const auto& collection = sheetCollections[id.sheetIndex]
        .spriteInstances[id.instanceIndex];
    return collection.instances[id.sheetID];
}

const std::vector<uint32_t> Scene::getSheets() const {
    return {};
}

const std::span<const SceneSheet> Scene::getToDraw() const {
    return std::span<const SceneSheet>(toDraw);
}

const uint32_t Scene::getID() {
    return nextSpriteID++;
}

const std::span<const SheetCollection> Scene::getSheetCollections() const {
    return sheetCollections;
}
