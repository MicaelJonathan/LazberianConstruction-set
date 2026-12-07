#include "SupportRecordWriter.h"
#include "GameOffsets.h"
#include "BitFieldIO.h"

#include <algorithm>
#include <iostream>

bool WriteSupportRecord(const std::string& isoPath, uint64_t dataOffset, int languageUsed, size_t index, const SupportRecord& record) {
    if (index >= SUPPORT_MAX_RECORDS) {
        std::cout << "[warning] Support not saved: invalid index." << std::endl;
        return false;
    }

    uint32_t hitRaw = std::min<uint32_t>(record.hitRaw, static_cast<uint32_t>(SUPPORT_HIT_MAX * SUPPORT_HIT_SCALE));
    uint32_t unknown = std::min<uint32_t>(record.unknown, static_cast<uint32_t>(SUPPORT_UNKNOWN_MAX));

    std::cout << "Saving support #" << index << " (hitRaw=" << hitRaw << ", unknown=" << unknown << ")..." << std::endl;

    bool allOk = true;
    uint64_t bases[2] = {
        dataOffset + SupportOffsets[languageUsed].first + static_cast<uint64_t>(index) * SUPPORT_STRIDE,
        dataOffset + SupportOffsets[languageUsed].second + static_cast<uint64_t>(index) * SUPPORT_STRIDE
    };

    for (uint64_t base : bases) {
        if (!WriteBitsToFile(isoPath, base + 4, 16, 0, hitRaw)) allOk = false;
        if (!WriteBitsToFile(isoPath, base + 6, 16, 0, unknown)) allOk = false;
    }

    return allOk;
}