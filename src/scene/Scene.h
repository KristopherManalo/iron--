#pragma once

#include <string>
#include <ostream>
#include <cstdint>
#include <span>
#include <unordered_set>
#include <vector>
#include "types/UserInput.h"
#include <types/SceneSheet.h>


class Scene {
public:
    std::vector<SceneSheet> toDraw;

    explicit Scene(std::string name = "Unnamed scene")
        : name(name) {
    }
    virtual ~Scene() = default;

    virtual const std::string& getName() const;

    virtual void initialize();
    virtual void update(float deltaTime, UserInput userIn) = 0;
    virtual void bindSheet(uint32_t sheetID);
    virtual void bindSheets(std::span<const uint32_t> sheetIDs);

    virtual const std::span<const uint32_t> getIds() const;

    virtual const std::vector<uint32_t> getSheets() const;

    virtual const std::span<const SceneSheet> getToDraw() const;
private:
    std::string name;
    std::vector<uint32_t> ids;
};

inline std::ostream& operator<<(std::ostream& os, const Scene& scene) {
	return os << scene.getName();
}

