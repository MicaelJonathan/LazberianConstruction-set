#include "SupportRecordReader.h"
#include "GameOffsets.h"

#include <fstream>

std::vector<SupportRecord> ReadSupportTable(const std::string& isoPath, uint64_t dataOffset, int languageUsed) {
    std::vector<SupportRecord> records;

    std::ifstream iso(isoPath, std::ios::binary);
    if (!iso.is_open()) {
        return records;
    }

    iso.seekg(static_cast<std::streamoff>(dataOffset + SupportOffsets[languageUsed].first));

    std::vector<uint8_t> buffer(SUPPORT_STRIDE * SUPPORT_MAX_RECORDS, 0);
    iso.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    if (!iso && !iso.eof()) {
        return records;
    }

    for (size_t i = 0; i < SUPPORT_MAX_RECORDS; ++i) {
        const uint8_t* p = buffer.data() + i * SUPPORT_STRIDE;
        SupportRecord record;
        record.beneficiaryId = static_cast<uint16_t>(p[0] | (p[1] << 8));
        record.supporterId = static_cast<uint16_t>(p[2] | (p[3] << 8));
        record.hitRaw = static_cast<uint16_t>(p[4] | (p[5] << 8));
        record.unknown = static_cast<uint16_t>(p[6] | (p[7] << 8));

        if (record.beneficiaryId == 0 && record.supporterId == 0 && record.hitRaw == 0 && record.unknown == 0) {
            break;
        }
        records.push_back(record);
    }

    return records;
}