#include "LearnedSkills.h"
#include "GameOffsets.h"
#include "GameTables.h"

#include <fstream>

const std::vector<std::string>& LearnedSkillNames() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> result;
        for (const std::string& skill : Skills) {
            if (skill != "--") {
                result.push_back(skill);
            }
        }
        return result;
        }();
    return names;
}

LearnedSkillsRecord ReadLearnedSkills(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId) {
    LearnedSkillsRecord record;
    if (characterId == 0) {
        return record;
    }

    uint64_t growthOffset = ComputeGrowthOffset(languageUsed, characterId);
    if (growthOffset + GROWTH_STRIDE > dataSize) {
        return record;
    }

    std::ifstream file(isoPath, std::ios::binary);
    if (!file.is_open()) {
        return record;
    }

    uint8_t bytes[LEARNED_SKILL_SLOT_COUNT * 2] = {};
    file.seekg(static_cast<std::streamoff>(dataOffset + growthOffset + LEARNED_LEVEL_BYTE_OFFSET));
    file.read(reinterpret_cast<char*>(bytes), sizeof(bytes));
    if (!file) {
        return record;
    }

    for (uint32_t i = 0; i < LEARNED_SKILL_SLOT_COUNT; ++i) {
        record.slots[i].level = bytes[i];
        record.slots[i].skillId = bytes[LEARNED_SKILL_SLOT_COUNT + i];
    }
    record.valid = true;
    return record;
}

bool WriteLearnedSkills(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId,
    const std::array<LearnedSkillSlot, LEARNED_SKILL_SLOT_COUNT>& slots) {
    if (characterId == 0) {
        return false;
    }

    uint8_t bytes[LEARNED_SKILL_SLOT_COUNT * 2] = {};
    for (uint32_t i = 0; i < LEARNED_SKILL_SLOT_COUNT; ++i) {
        const LearnedSkillSlot& slot = slots[i];
        if (slot.skillId == LEARNED_SKILL_EMPTY) {
            bytes[i] = 0;
            bytes[LEARNED_SKILL_SLOT_COUNT + i] = LEARNED_SKILL_EMPTY;
            continue;
        }
        if (slot.level > LEARNED_LEVEL_MAX) {
            return false;
        }
        for (uint32_t other = i + 1; other < LEARNED_SKILL_SLOT_COUNT; ++other) {
            if (slots[other].skillId == slot.skillId) {
                return false;
            }
        }
        bytes[i] = slot.level;
        bytes[LEARNED_SKILL_SLOT_COUNT + i] = slot.skillId;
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
        file.clear();
        file.seekp(static_cast<std::streamoff>(dataOffset + relative + LEARNED_LEVEL_BYTE_OFFSET));
        file.write(reinterpret_cast<const char*>(bytes), sizeof(bytes));
        if (!file.good()) {
            allOk = false;
        }
    }
    file.flush();
    return allOk && file.good();
}