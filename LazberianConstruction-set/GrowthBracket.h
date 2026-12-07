#pragma once
#include <array>
#include <cstdint>
#include <string>

inline constexpr uint32_t GROWTH_BRACKET_BYTE_OFFSET = 2;
inline constexpr int GROWTH_BRACKET_BIT_OFFSET = 5;
inline constexpr int GROWTH_BRACKET_BIT_WIDTH = 2;

// Stored values 1..3 map to choice index 0..2.
inline constexpr int GROWTH_BRACKET_MIN_RAW = 1;
inline constexpr int GROWTH_BRACKET_MAX_RAW = 3;

inline const std::array<const char*, 3> GrowthBracketNames = { "None", "Loose", "Tight" };

// Returns the stored value (0 = not a known bracket).
int ReadGrowthBracket(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId);

bool WriteGrowthBracket(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t characterId, int rawValue);