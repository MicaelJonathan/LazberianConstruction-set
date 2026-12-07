#include "ClassWeaponTypes.h"
#include "GameOffsets.h"

#include <fstream>

namespace {
    constexpr size_t SPAN_BYTES = 3;
    constexpr uint32_t FIELD_MASK = (1u << CLASS_WEAPON_TYPES_BIT_WIDTH) - 1u;

    bool ReadSpan(std::fstream& file, uint64_t offset, uint8_t* buffer) {
        file.clear();
        file.seekg(static_cast<std::streamoff>(offset));
        file.read(reinterpret_cast<char*>(buffer), SPAN_BYTES);
        return static_cast<bool>(file);
    }
}

uint32_t ReadClassWeaponTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId) {
    if (classId == 0) {
        return 0;
    }

    std::fstream file(isoPath, std::ios::in | std::ios::binary);
    if (!file.is_open()) {
        return 0;
    }

    uint8_t buffer[SPAN_BYTES] = {};
    uint64_t offset = dataOffset + ComputeClassOffset(languageUsed, classId) + CLASS_WEAPON_TYPES_BYTE_OFFSET;
    if (!ReadSpan(file, offset, buffer)) {
        return 0;
    }

    uint32_t raw = buffer[0] | (static_cast<uint32_t>(buffer[1]) << 8) | (static_cast<uint32_t>(buffer[2]) << 16);
    return (raw >> CLASS_WEAPON_TYPES_BIT_OFFSET) & FIELD_MASK;
}

bool WriteClassWeaponTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId, uint32_t mask) {
    if (classId == 0) {
        return false;
    }

    std::fstream file(isoPath, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    const uint64_t relativeOffsets[2] = {
        ComputeClassOffset(languageUsed, classId),
        ClassOffsets[languageUsed].second + static_cast<uint64_t>(classId - 1) * CLASS_STRIDE
    };

    const uint32_t fieldBits = FIELD_MASK << CLASS_WEAPON_TYPES_BIT_OFFSET;
    const uint32_t newBits = (mask & FIELD_MASK) << CLASS_WEAPON_TYPES_BIT_OFFSET;

    bool allOk = true;
    for (uint64_t relative : relativeOffsets) {
        uint64_t offset = dataOffset + relative + CLASS_WEAPON_TYPES_BYTE_OFFSET;
        uint8_t buffer[SPAN_BYTES] = {};
        if (!ReadSpan(file, offset, buffer)) {
            allOk = false;
            continue;
        }

        uint32_t raw = buffer[0] | (static_cast<uint32_t>(buffer[1]) << 8) | (static_cast<uint32_t>(buffer[2]) << 16);
        raw = (raw & ~fieldBits) | newBits;
        buffer[0] = static_cast<uint8_t>(raw & 0xFFu);
        buffer[1] = static_cast<uint8_t>((raw >> 8) & 0xFFu);
        buffer[2] = static_cast<uint8_t>((raw >> 16) & 0xFFu);

        file.clear();
        file.seekp(static_cast<std::streamoff>(offset));
        file.write(reinterpret_cast<const char*>(buffer), SPAN_BYTES);
        if (!file.good()) {
            allOk = false;
        }
    }
    file.flush();
    return allOk && file.good();
}

uint32_t ReadClassShieldTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId) {
    if (classId == 0) {
        return 0;
    }

    std::ifstream file(isoPath, std::ios::binary);
    if (!file.is_open()) {
        return 0;
    }

    uint8_t value = 0;
    file.seekg(static_cast<std::streamoff>(dataOffset + ComputeClassOffset(languageUsed, classId) + CLASS_SHIELD_TYPES_BYTE_OFFSET));
    file.read(reinterpret_cast<char*>(&value), 1);
    if (!file) {
        return 0;
    }
    return (value >> CLASS_SHIELD_TYPES_BIT_OFFSET) & ((1u << CLASS_SHIELD_TYPES_BIT_WIDTH) - 1u);
}

bool WriteClassShieldTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId, uint32_t mask) {
    if (classId == 0) {
        return false;
    }

    std::fstream file(isoPath, std::ios::in | std::ios::out | std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    const uint64_t relativeOffsets[2] = {
        ComputeClassOffset(languageUsed, classId),
        ClassOffsets[languageUsed].second + static_cast<uint64_t>(classId - 1) * CLASS_STRIDE
    };

    const uint32_t fieldBits = ((1u << CLASS_SHIELD_TYPES_BIT_WIDTH) - 1u) << CLASS_SHIELD_TYPES_BIT_OFFSET;
    const uint32_t newBits = (mask << CLASS_SHIELD_TYPES_BIT_OFFSET) & fieldBits;

    bool allOk = true;
    for (uint64_t relative : relativeOffsets) {
        uint64_t offset = dataOffset + relative + CLASS_SHIELD_TYPES_BYTE_OFFSET;
        uint8_t value = 0;
        file.clear();
        file.seekg(static_cast<std::streamoff>(offset));
        file.read(reinterpret_cast<char*>(&value), 1);
        if (!file) {
            allOk = false;
            continue;
        }

        value = static_cast<uint8_t>((value & ~fieldBits) | newBits);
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