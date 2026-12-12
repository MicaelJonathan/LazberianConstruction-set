#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "GameOffsets.h"

//0 = Japanese, 1 = English.
inline constexpr LanguageOffsetPair TerrainOffsets[2] = {
    { 0x0CD7928, 0x08EB3BFC },
    { 0x0CCE128, 0x08ECB3FC },
};

inline constexpr uint32_t TERRAIN_KIND_COUNT = 64;
inline constexpr uint32_t MOVEMENT_TYPE_COUNT = 14;

inline constexpr uint32_t TERRAIN_COST_HEADER_SIZE = 8;
inline constexpr uint32_t TERRAIN_COST_ROW_SIZE = 68;
inline constexpr uint32_t TERRAIN_COST_ROW_MOUNT_BYTE = 0;
inline constexpr uint32_t TERRAIN_COST_ROW_COSTS_BYTE = 4;
inline constexpr uint8_t TERRAIN_COST_BLOCKED = 255;
inline constexpr uint8_t TERRAIN_COST_MIN = 1;

inline constexpr uint32_t TERRAIN_KIND_TABLE_OFFSET = 0x420;
inline constexpr uint32_t TERRAIN_KIND_HEADER_SIZE = 4;
inline constexpr uint32_t TERRAIN_KIND_ROW_SIZE = 24;
inline constexpr uint32_t TERRAIN_KIND_AVOID_BYTE = 0x00;
inline constexpr uint32_t TERRAIN_KIND_RECOVERY_BYTE = 0x10;
inline constexpr uint32_t TERRAIN_KIND_FLAGS_BYTE = 0x14;
inline constexpr uint32_t TERRAIN_KIND_FLYERS_CANNOT_STOP_FLAG = 0x40;
inline constexpr int TERRAIN_AVOID_MIN = -99;
inline constexpr int TERRAIN_AVOID_MAX = 99;
inline constexpr int TERRAIN_RECOVERY_MIN = -100;
inline constexpr int TERRAIN_RECOVERY_MAX = 100;

inline constexpr uint64_t TERRAIN_REGION_SIZE = TERRAIN_KIND_TABLE_OFFSET + TERRAIN_KIND_HEADER_SIZE + static_cast<uint64_t>(TERRAIN_KIND_COUNT) * TERRAIN_KIND_ROW_SIZE;

struct TerrainKind {
    int avoid = 0;
    int recovery = 0;
    bool flyersCannotStop = false;
};

struct MovementTypeCosts {
    uint8_t mount = 0;
    std::array<uint8_t, TERRAIN_KIND_COUNT> costs{};
};

std::vector<std::string> LoadTerrainNames(const std::string& path = "assets/refs/terrainNames");

// "1.5" for 15, "X" for blocked.
std::string FormatTerrainCost(uint8_t raw);

bool ParseTerrainCost(const std::string& text, uint8_t& raw);

bool ReadMovementTypeCosts(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t typeId, MovementTypeCosts& out);

bool WriteMovementTypeCosts(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t typeId,
    const std::array<uint8_t, TERRAIN_KIND_COUNT>& costs);

bool ReadTerrainKinds(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, std::array<TerrainKind, TERRAIN_KIND_COUNT>& out);

bool WriteTerrainKinds(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed,
    const std::array<TerrainKind, TERRAIN_KIND_COUNT>& kinds);