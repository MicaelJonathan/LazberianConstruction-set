#include "TerrainTables.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace {
    uint32_t ReadU32(const uint8_t* p) {
        uint32_t v;
        std::memcpy(&v, p, sizeof(v));
        return v;
    }

    int32_t ReadI32(const uint8_t* p) {
        int32_t v;
        std::memcpy(&v, p, sizeof(v));
        return v;
    }

    void WriteI32(uint8_t* p, int32_t v) {
        std::memcpy(p, &v, sizeof(v));
    }

    void WriteU32(uint8_t* p, uint32_t v) {
        std::memcpy(p, &v, sizeof(v));
    }

    bool ReadBlock(std::istream& file, uint64_t offset, std::vector<uint8_t>& out, size_t size) {
        out.assign(size, 0);
        file.clear();
        file.seekg(static_cast<std::streamoff>(offset));
        file.read(reinterpret_cast<char*>(out.data()), static_cast<std::streamsize>(size));
        return static_cast<bool>(file);
    }

    bool CopyInBounds(uint64_t relativeBase, uint64_t dataSize) {
        return relativeBase + TERRAIN_REGION_SIZE <= dataSize;
    }

    bool CostHeaderValid(const std::vector<uint8_t>& region) {
        return region.size() >= TERRAIN_COST_HEADER_SIZE
            && ReadU32(region.data()) == TERRAIN_KIND_COUNT
            && ReadU32(region.data() + 4) == MOVEMENT_TYPE_COUNT;
    }

    bool KindHeaderValid(const std::vector<uint8_t>& region) {
        return region.size() >= TERRAIN_KIND_TABLE_OFFSET + TERRAIN_KIND_HEADER_SIZE
            && ReadU32(region.data() + TERRAIN_KIND_TABLE_OFFSET) == TERRAIN_KIND_COUNT;
    }

    bool ReadRegion(std::istream& file, uint64_t dataOffset, uint64_t dataSize, uint64_t relativeBase, std::vector<uint8_t>& region) {
        if (!CopyInBounds(relativeBase, dataSize)) {
            return false;
        }
        return ReadBlock(file, dataOffset + relativeBase, region, static_cast<size_t>(TERRAIN_REGION_SIZE))
            && CostHeaderValid(region) && KindHeaderValid(region);
    }

    bool WriteRegionBack(std::fstream& file, uint64_t absoluteOffset, const std::vector<uint8_t>& region) {
        file.clear();
        file.seekp(static_cast<std::streamoff>(absoluteOffset));
        file.write(reinterpret_cast<const char*>(region.data()), static_cast<std::streamsize>(region.size()));
        return file.good();
    }

    // Reads both copies, lets the edit change them, then writes both back. Nothing is written unless both copies look valid.
    template <typename Edit>
    bool EditBothCopies(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, Edit edit) {
        if (languageUsed < 0 || languageUsed > 1) {
            return false;
        }
        std::fstream file(isoPath, std::ios::in | std::ios::out | std::ios::binary);
        if (!file.is_open()) {
            return false;
        }

        const uint64_t bases[2] = { TerrainOffsets[languageUsed].first, TerrainOffsets[languageUsed].second };
        std::vector<uint8_t> regions[2];
        for (int i = 0; i < 2; ++i) {
            if (!ReadRegion(file, dataOffset, dataSize, bases[i], regions[i])) {
                return false;
            }
        }
        for (int i = 0; i < 2; ++i) {
            if (!edit(regions[i])) {
                return false;
            }
        }
        bool ok = true;
        for (int i = 0; i < 2; ++i) {
            ok = WriteRegionBack(file, dataOffset + bases[i], regions[i]) && ok;
        }
        file.flush();
        return ok && file.good();
    }
}

std::vector<std::string> LoadTerrainNames(const std::string& path) {
    std::vector<std::string> names(TERRAIN_KIND_COUNT);
    std::ifstream file(path);
    if (!file.is_open()) {
        return names;
    }

    std::string line;
    while (std::getline(file, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        size_t first = line.find(',');
        if (first == std::string::npos) {
            continue;
        }
        size_t second = line.find(',', first + 1);
        if (second == std::string::npos) {
            continue;
        }
        if (line.compare(0, first, "terrain") != 0) {
            continue;
        }
        char* end = nullptr;
        std::string idText = line.substr(first + 1, second - first - 1);
        long id = std::strtol(idText.c_str(), &end, 10);
        if (end == idText.c_str() || id < 0 || id >= static_cast<long>(TERRAIN_KIND_COUNT)) {
            continue;
        }
        names[static_cast<size_t>(id)] = line.substr(second + 1);
    }
    return names;
}

std::string FormatTerrainCost(uint8_t raw) {
    if (raw == TERRAIN_COST_BLOCKED) {
        return "X";
    }
    std::ostringstream oss;
    oss << (raw / 10);
    if (raw % 10 != 0) {
        oss << '.' << (raw % 10);
    }
    return oss.str();
}

bool ParseTerrainCost(const std::string& text, uint8_t& raw) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return false;
    }
    size_t end = text.find_last_not_of(" \t\r\n");
    std::string trimmed = text.substr(start, end - start + 1);

    if (trimmed == "x" || trimmed == "X" || trimmed == "\xC3\x97") {
        raw = TERRAIN_COST_BLOCKED;
        return true;
    }
    for (char& ch : trimmed) {
        if (ch == ',') {
            ch = '.';
        }
    }
    char* parseEnd = nullptr;
    double value = std::strtod(trimmed.c_str(), &parseEnd);
    if (parseEnd == trimmed.c_str() || *parseEnd != '\0') {
        return false;
    }
    long tenths = std::lround(value * 10.0);
    if (tenths < TERRAIN_COST_MIN || tenths >= TERRAIN_COST_BLOCKED) {
        return false;
    }
    raw = static_cast<uint8_t>(tenths);
    return true;
}

bool ReadMovementTypeCosts(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t typeId, MovementTypeCosts& out) {
    if (languageUsed < 0 || languageUsed > 1 || typeId >= MOVEMENT_TYPE_COUNT) {
        return false;
    }
    std::ifstream file(isoPath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::vector<uint8_t> region;
    if (!ReadRegion(file, dataOffset, dataSize, TerrainOffsets[languageUsed].first, region)) {
        return false;
    }
    const uint8_t* row = region.data() + TERRAIN_COST_HEADER_SIZE + static_cast<size_t>(typeId) * TERRAIN_COST_ROW_SIZE;
    out.mount = row[TERRAIN_COST_ROW_MOUNT_BYTE];
    for (uint32_t t = 0; t < TERRAIN_KIND_COUNT; ++t) {
        out.costs[t] = row[TERRAIN_COST_ROW_COSTS_BYTE + t];
    }
    return true;
}

bool WriteMovementTypeCosts(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, uint32_t typeId,
    const std::array<uint8_t, TERRAIN_KIND_COUNT>& costs) {
    if (typeId >= MOVEMENT_TYPE_COUNT) {
        return false;
    }
    for (uint8_t cost : costs) {
        if (cost < TERRAIN_COST_MIN) {
            return false;
        }
    }
    return EditBothCopies(isoPath, dataOffset, dataSize, languageUsed, [&](std::vector<uint8_t>& region) {
        uint8_t* row = region.data() + TERRAIN_COST_HEADER_SIZE + static_cast<size_t>(typeId) * TERRAIN_COST_ROW_SIZE;
        for (uint32_t t = 0; t < TERRAIN_KIND_COUNT; ++t) {
            row[TERRAIN_COST_ROW_COSTS_BYTE + t] = costs[t];
        }
        return true;
        });
}

bool ReadTerrainKinds(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed, std::array<TerrainKind, TERRAIN_KIND_COUNT>& out) {
    if (languageUsed < 0 || languageUsed > 1) {
        return false;
    }
    std::ifstream file(isoPath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    std::vector<uint8_t> region;
    if (!ReadRegion(file, dataOffset, dataSize, TerrainOffsets[languageUsed].first, region)) {
        return false;
    }
    for (uint32_t t = 0; t < TERRAIN_KIND_COUNT; ++t) {
        const uint8_t* row = region.data() + TERRAIN_KIND_TABLE_OFFSET + TERRAIN_KIND_HEADER_SIZE + static_cast<size_t>(t) * TERRAIN_KIND_ROW_SIZE;
        out[t].avoid = ReadI32(row + TERRAIN_KIND_AVOID_BYTE);
        out[t].recovery = ReadI32(row + TERRAIN_KIND_RECOVERY_BYTE);
        out[t].flyersCannotStop = (ReadU32(row + TERRAIN_KIND_FLAGS_BYTE) & TERRAIN_KIND_FLYERS_CANNOT_STOP_FLAG) != 0;
    }
    return true;
}

bool WriteTerrainKinds(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize, int languageUsed,
    const std::array<TerrainKind, TERRAIN_KIND_COUNT>& kinds) {
    for (const TerrainKind& kind : kinds) {
        if (kind.avoid < TERRAIN_AVOID_MIN || kind.avoid > TERRAIN_AVOID_MAX
            || kind.recovery < TERRAIN_RECOVERY_MIN || kind.recovery > TERRAIN_RECOVERY_MAX) {
            return false;
        }
    }
    return EditBothCopies(isoPath, dataOffset, dataSize, languageUsed, [&](std::vector<uint8_t>& region) {
        for (uint32_t t = 0; t < TERRAIN_KIND_COUNT; ++t) {
            uint8_t* row = region.data() + TERRAIN_KIND_TABLE_OFFSET + TERRAIN_KIND_HEADER_SIZE + static_cast<size_t>(t) * TERRAIN_KIND_ROW_SIZE;
            WriteI32(row + TERRAIN_KIND_AVOID_BYTE, kinds[t].avoid);
            WriteI32(row + TERRAIN_KIND_RECOVERY_BYTE, kinds[t].recovery);
            uint32_t flags = ReadU32(row + TERRAIN_KIND_FLAGS_BYTE);
            flags = kinds[t].flyersCannotStop ? (flags | TERRAIN_KIND_FLYERS_CANNOT_STOP_FLAG) : (flags & ~TERRAIN_KIND_FLYERS_CANNOT_STOP_FLAG);
            WriteU32(row + TERRAIN_KIND_FLAGS_BYTE, flags);
        }
        return true;
        });
}