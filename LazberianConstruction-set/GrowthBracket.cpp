#include "GrowthBracket.h"
#include "GameOffsets.h"

#include <fstream>

namespace {
    constexpr uint32_t FIELD_BITS = ((1u << GROWTH_BRACKET_BIT_WIDTH) - 1u) << GROWTH_BRACKET_BIT_OFFSET;
}

int ReadGrowthBracket(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId) {
    if (characterId == 0) {
        return 0;
    }

    uint64_t growthOffset = ComputeGrowthOffset(languageUsed, characterId);
    if (growthOffset + GROWTH_STRIDE > dataSize) {
        return 0;
    }

    std::ifstream file(isoPath, std::ios::binary);
    if (!file.is_open()) {
        return 0;
    }

    uint8_t value = 0;
    file.seekg(static_cast<std::streamoff>(dataOffset + growthOffset + GROWTH_BRACKET_BYTE_OFFSET));
    file.read(reinterpret_cast<char*>(&value), 1);
    if (!file) {
        return 0;
    }
    return static_cast<int>((value & FIELD_BITS) >> GROWTH_BRACKET_BIT_OFFSET);
}

bool WriteGrowthBracket(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId, int rawValue) {
    if (characterId == 0 || rawValue < GROWTH_BRACKET_MIN_RAW || rawValue > GROWTH_BRACKET_MAX_RAW) {
        return false;
    }

    const uint64_t relativeOffsets[2] = {
        ComputeGrowthOffset(languageUsed, characterId),
        GrowthOffsets[languageUsed].second + static_cast<uint64_t>(characterId - 1) * GROWTH_STRIDE
    };

    std::fstream file(isoPath, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    bool allOk = true;
    for (uint64_t relative : relativeOffsets) {
        if (relative + GROWTH_STRIDE > dataSize) {
            allOk = false;
            continue;
        }

        uint64_t offset = dataOffset + relative + GROWTH_BRACKET_BYTE_OFFSET;
        uint8_t value = 0;
        file.clear();
        file.seekg(static_cast<std::streamoff>(offset));
        file.read(reinterpret_cast<char*>(&value), 1);
        if (!file) {
            allOk = false;
            continue;
        }

        value = static_cast<uint8_t>((value & ~FIELD_BITS) | ((static_cast<uint32_t>(rawValue) << GROWTH_BRACKET_BIT_OFFSET) & FIELD_BITS));
        file.clear();
        file.seekp(static_cast<std::streamoff>(offset));
        file.write(reinterpret_cast<const char*>(&value), 1);
        if (!file.good()) {
            allOk = false;
        }
    }
    file.flush();
    return allOk && file.good();
}