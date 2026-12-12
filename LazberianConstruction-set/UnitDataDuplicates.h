#pragma once
#include <cstdint>
#include <string>
#include <vector>

inline constexpr const char* UNITDATA_PAIRS_PATH = "temp/unitdataPairs";

int BuildUnitDataPairs(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize);

struct UnitDataDuplicateReport {
    int copied = 0;
    std::vector<std::string> copiedLines;
    std::vector<std::string> skippedLines;
};

UnitDataDuplicateReport DuplicateEditedUnitData(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize);

int CountEditedUnitData();