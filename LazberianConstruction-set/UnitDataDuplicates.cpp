#include "UnitDataDuplicates.h"
#include "UnitDataScanner.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

namespace {
    constexpr size_t UNIT_SIG_SIZE = 8;
    constexpr size_t ENDC_SIG_SIZE = 4;
    constexpr size_t STEP = 4;
    constexpr uint64_t MAX_GROUP_BYTES = 4ull * 1024 * 1024;

    struct GroupInfo {
        uint64_t size = 0;
        uint32_t records = 0;
        uint64_t hash = 0;
        bool valid = false;
    };

    std::string FormatAddress(uint64_t address) {
        std::ostringstream oss;
        oss << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(8) << address;
        return oss.str();
    }

    GroupInfo ReadGroupInfo(std::ifstream& iso, uint64_t dataOffset, uint64_t dataSize, uint64_t address, uint64_t nextAddress) {
        GroupInfo info;
        if (address >= dataSize) {
            return info;
        }

        uint64_t limit = std::min<uint64_t>(MAX_GROUP_BYTES, dataSize - address);
        if (nextAddress > address) {
            limit = std::min<uint64_t>(limit, nextAddress - address);
        }
        if (limit < UNIT_SIG_SIZE) {
            return info;
        }

        std::vector<uint8_t> buffer(static_cast<size_t>(limit));
        iso.clear();
        iso.seekg(static_cast<std::streamoff>(dataOffset + address));
        iso.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        if (!iso && !iso.eof()) {
            return info;
        }

        static const uint8_t unitSignature[UNIT_SIG_SIZE] = { 0x55, 0x4E, 0x49, 0x54, 0x00, 0x00, 0x00, 0x00 };
        static const uint8_t endSignature[ENDC_SIG_SIZE] = { 0x45, 0x4E, 0x44, 0x43 };

        for (size_t pos = 0; pos + UNIT_SIG_SIZE <= buffer.size(); pos += STEP) {
            if (std::memcmp(buffer.data() + pos, unitSignature, UNIT_SIG_SIZE) == 0) {
                ++info.records;
            }
            else if (std::memcmp(buffer.data() + pos, endSignature, ENDC_SIG_SIZE) == 0) {
                info.size = pos + ENDC_SIG_SIZE;
                uint64_t hash = 1469598103934665603ull;
                for (uint64_t i = 0; i < info.size; ++i) {
                    hash = (hash ^ buffer[static_cast<size_t>(i)]) * 1099511628211ull;
                }
                info.hash = hash;
                info.valid = true;
                return info;
            }
        }
        return info;
    }

    std::map<uint64_t, uint64_t> LoadPairsByAddress() {
        std::map<uint64_t, uint64_t> pairs;
        std::ifstream file(UNITDATA_PAIRS_PATH);
        std::string line;
        while (std::getline(file, line)) {
            size_t hashPos = line.find('#');
            if (hashPos == std::string::npos) {
                continue;
            }
            std::istringstream iss(line.substr(hashPos + 1));
            std::string first, second;
            if (!(iss >> first >> second)) {
                continue;
            }
            try {
                uint64_t a = std::stoull(first, nullptr, 16);
                uint64_t b = std::stoull(second, nullptr, 16);
                pairs[a] = b;
                pairs[b] = a;
            }
            catch (...) {
            }
        }
        return pairs;
    }
}

int BuildUnitDataPairs(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize) {
    std::vector<UnitDataEntry> entries = LoadUnitDataRefSheet();
    if (entries.empty()) {
        return 0;
    }

    std::ifstream iso(isoPath, std::ios::binary);
    if (!iso.is_open()) {
        return 0;
    }

    std::vector<GroupInfo> infos(entries.size());
    for (size_t i = 0; i < entries.size(); ++i) {
        uint64_t next = (i + 1 < entries.size()) ? entries[i + 1].address : 0;
        infos[i] = ReadGroupInfo(iso, dataOffset, dataSize, entries[i].address, next);
    }

    std::vector<int> partner(entries.size(), -1);
    std::map<uint64_t, size_t> indexByAddress;
    for (size_t i = 0; i < entries.size(); ++i) {
        indexByAddress[entries[i].address] = i;
    }

    for (const auto& [a, b] : LoadPairsByAddress()) {
        auto ia = indexByAddress.find(a);
        auto ib = indexByAddress.find(b);
        if (ia == indexByAddress.end() || ib == indexByAddress.end() || ia->second == ib->second) {
            continue;
        }
        const GroupInfo& left = infos[ia->second];
        const GroupInfo& right = infos[ib->second];
        if (left.valid && right.valid && left.size == right.size) {
            partner[ia->second] = static_cast<int>(ib->second);
        }
    }

    for (size_t i = 0; i + 1 < entries.size(); ++i) {
        if (partner[i] != -1 || partner[i + 1] != -1 || !infos[i].valid || !infos[i + 1].valid) {
            continue;
        }
        if (infos[i].size == infos[i + 1].size && infos[i].hash == infos[i + 1].hash) {
            partner[i] = static_cast<int>(i + 1);
            partner[i + 1] = static_cast<int>(i);
        }
    }

    for (size_t i = 0; i + 1 < entries.size(); ++i) {
        if (partner[i] != -1 || partner[i + 1] != -1 || !infos[i].valid || !infos[i + 1].valid) {
            continue;
        }
        if (infos[i].size == infos[i + 1].size && infos[i].records == infos[i + 1].records) {
            partner[i] = static_cast<int>(i + 1);
            partner[i + 1] = static_cast<int>(i);
        }
    }

    std::filesystem::create_directory("temp");
    std::ofstream out(UNITDATA_PAIRS_PATH, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return 0;
    }

    int pairCount = 0;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (partner[i] > static_cast<int>(i)) {
            const UnitDataEntry& second = entries[static_cast<size_t>(partner[i])];
            out << entries[i].name << " = " << second.name << " # " << FormatAddress(entries[i].address) << " " << FormatAddress(second.address) << "\n";
            ++pairCount;
        }
    }
    std::cout << "Unitdata pairs found: " << pairCount << " (saved to " << UNITDATA_PAIRS_PATH << ")" << std::endl;
    return pairCount;
}

int CountEditedUnitData() {
    std::vector<UnitDataEntry> entries = LoadUnitDataRefSheet();
    return static_cast<int>(std::count_if(entries.begin(), entries.end(), [](const UnitDataEntry& entry) { return entry.edited; }));
}

UnitDataDuplicateReport DuplicateEditedUnitData(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize) {
    UnitDataDuplicateReport report;

    std::vector<UnitDataEntry> entries = LoadUnitDataRefSheet();
    std::map<uint64_t, uint64_t> pairs = LoadPairsByAddress();

    std::map<uint64_t, size_t> indexByAddress;
    for (size_t i = 0; i < entries.size(); ++i) {
        indexByAddress[entries[i].address] = i;
    }

    std::fstream iso(isoPath, std::ios::in | std::ios::out | std::ios::binary);
    if (!iso.is_open()) {
        report.skippedLines.push_back("Could not open the ISO for writing.");
        return report;
    }

    std::ifstream reader(isoPath, std::ios::binary);

    for (size_t i = 0; i < entries.size(); ++i) {
        const UnitDataEntry& source = entries[i];
        if (!source.edited) {
            continue;
        }

        auto pairIt = pairs.find(source.address);
        auto targetIt = (pairIt == pairs.end()) ? indexByAddress.end() : indexByAddress.find(pairIt->second);
        if (targetIt == indexByAddress.end()) {
            report.skippedLines.push_back(source.name + ": no duplicate found.");
            continue;
        }

        const UnitDataEntry& target = entries[targetIt->second];
        if (target.edited) {
            report.skippedLines.push_back(source.name + ": " + target.name + " was edited too, nothing was copied.");
            continue;
        }

        uint64_t sourceNext = (i + 1 < entries.size()) ? entries[i + 1].address : 0;
        uint64_t targetNext = (targetIt->second + 1 < entries.size()) ? entries[targetIt->second + 1].address : 0;
        GroupInfo sourceInfo = ReadGroupInfo(reader, dataOffset, dataSize, source.address, sourceNext);
        GroupInfo targetInfo = ReadGroupInfo(reader, dataOffset, dataSize, target.address, targetNext);
        if (!sourceInfo.valid || !targetInfo.valid || sourceInfo.size != targetInfo.size) {
            report.skippedLines.push_back(source.name + ": " + target.name + " has a different size, nothing was copied.");
            continue;
        }

        std::vector<char> data(static_cast<size_t>(sourceInfo.size));
        reader.clear();
        reader.seekg(static_cast<std::streamoff>(dataOffset + source.address));
        reader.read(data.data(), static_cast<std::streamsize>(data.size()));
        if (!reader) {
            report.skippedLines.push_back(source.name + ": could not read the group.");
            continue;
        }

        iso.clear();
        iso.seekp(static_cast<std::streamoff>(dataOffset + target.address));
        iso.write(data.data(), static_cast<std::streamsize>(data.size()));
        iso.flush();
        if (!iso.good()) {
            report.skippedLines.push_back(source.name + ": failed writing to " + target.name + ".");
            continue;
        }

        MarkUnitDataEdited(source.address, false);
        ++report.copied;
        report.copiedLines.push_back(source.name + " -> " + target.name + " (" + std::to_string(sourceInfo.size) + " bytes)");
    }

    return report;
}