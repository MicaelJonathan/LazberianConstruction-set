#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct SupportRecord {
    uint16_t beneficiaryId = 0;
    uint16_t supporterId = 0;
    uint16_t hitRaw = 0;
    uint16_t unknown = 0;
};

std::vector<SupportRecord> ReadSupportTable(const std::string& isoPath, uint64_t dataOffset, int languageUsed);