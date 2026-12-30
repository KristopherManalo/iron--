// DrawInstruction.h
#pragma once
#include <cstdint>
#include <vector>

struct SceneSheet {
    uint32_t sheetIndex;
    std::vector<uint32_t> collections;
};