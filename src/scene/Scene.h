#pragma once

#include <string>
#include <ostream>
#include <cstdint>
#include <span>
#include <unordered_set>
#include <vector>
#include "types/ApplicationContext.h"
#include <types/SceneSheet.h>
#include <types/SpriteInstance.h>
#include <unordered_map>
#include <optional>

struct SheetCollection{
    uint32_t sheetIndex;
    std::vector<SpriteInstances> spriteInstances;
    std::vector<uint32_t> boundInstances;
};

class Scene {
public:
    std::vector<SceneSheet> toDraw;

    explicit Scene(
        std::string name = "Unnamed scene"
    ) : name(name) {
    }

    virtual ~Scene() = default;

    virtual const std::string& getName() const;

    virtual void initialize();
    virtual void update(
        float deltaTime, 
        ApplicationContext& appCtxt 
    ) = 0;
    
    void bindSheet(
        uint32_t sheetIndex
    );

    void bindSheet(
        std::span<const uint32_t> sheetIndexes
    );

    void bindInstance(
        uint32_t sheetIndex,
        uint32_t instanceIndex
    );

    const std::optional<uint32_t> addInstanceCollection(
        uint32_t sheetIndex,
        RenderSpace space = RenderSpace::World
    );

    const std::optional<SpriteID> addSprite(
        uint32_t sheetIndex, 
        uint32_t instanceIndex,
        SpriteInstance instance
    );

    bool removeSprite(
        SpriteID id
    );

    SpriteInstance& getSprite(
        SpriteID id
    );
    const SpriteInstance& getSprite(
        SpriteID id
    ) const;

    //virtual const std::span<const uint32_t> getIds() const;

    virtual const std::vector<uint32_t> getSheets() const;

    virtual const std::span<const SceneSheet> getToDraw() const;

    const uint32_t getID();

    const std::span<const SheetCollection> getSheetCollections() const;
private:
    std::string name;
    //std::vector<uint32_t> ids;
    std::vector<SheetCollection> sheetCollections;
    //std::unordered_map<uint32_t, uint32_t> sheetLocation;
    uint32_t nextSpriteID = 0;

    
};

inline std::ostream& operator<<(std::ostream& os, const Scene& scene) {
	return os << scene.getName();
}

