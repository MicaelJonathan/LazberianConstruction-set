#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

inline constexpr uint8_t UNITSEEK_SIGNATURE[8] = { 0x55, 0x4E, 0x49, 0x54, 0x00, 0x00, 0x00, 0x00 }; // "UNIT" + 4 zeroes, to avoid catching unrelated UNIT strings.
inline constexpr uint8_t ENDC_SIGNATURE[4] = { 0x45, 0x4E, 0x44, 0x43 };                             // "ENDC"

// Save to temp/unitdataRefSheet: "unitdataXXX = 0xADDRESS".
struct UnitDataEntry {
    std::string name;
    uint64_t address = 0;
    bool edited = false;
};

// SCAN DATA3
int ScanUnitData(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize);

std::vector<UnitDataEntry> LoadUnitDataRefSheet(const std::string& path = "temp/unitdataRefSheet");

bool MarkUnitDataEdited(uint64_t address, bool edited = true, const std::string& path = "temp/unitdataRefSheet");

std::unordered_map<std::string, std::string> LoadUnitDataNameRef(const std::string& path = "unitDataNameRef");