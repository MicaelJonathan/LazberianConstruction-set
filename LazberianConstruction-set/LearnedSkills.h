#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

inline constexpr uint32_t LEARNED_SKILL_SLOT_COUNT = 6;
inline constexpr uint32_t LEARNED_LEVEL_BYTE_OFFSET = 20;
inline constexpr uint32_t LEARNED_SKILL_BYTE_OFFSET = 26;
inline constexpr uint8_t LEARNED_SKILL_EMPTY = 255;
inline constexpr int LEARNED_LEVEL_MAX = 63;

struct LearnedSkillSlot {
    uint8_t skillId = LEARNED_SKILL_EMPTY;
    uint8_t level = 0;
};

struct LearnedSkillsRecord {
    bool valid = false;
    std::array<LearnedSkillSlot, LEARNED_SKILL_SLOT_COUNT> slots{};
};

const std::vector<std::string>& LearnedSkillNames();

LearnedSkillsRecord ReadLearnedSkills(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId);

bool WriteLearnedSkills(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId,
    const std::array<LearnedSkillSlot, LEARNED_SKILL_SLOT_COUNT>& slots);