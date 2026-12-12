#include "UnitDataScanner.h"

#include <fstream>
#include <vector>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <cstring>
#include <cctype>

namespace {
    constexpr size_t UNIT_SIG_SIZE = 8;
    constexpr size_t ENDC_SIG_SIZE = 4;
    constexpr size_t STEP = 4;
    constexpr size_t CHUNK_SIZE = 16 * 1024 * 1024; // 16 MB at a time... again... RAM is expensive these days...

    enum class ScanState {
        SearchingUnit,
        SearchingEndc
    };

    bool MatchesSignature(const uint8_t* data, const uint8_t* signature, size_t length) {
        for (size_t i = 0; i < length; ++i) {
            if (data[i] != signature[i]) {
                return false;
            }
        }
        return true;
    }

    std::string FormatAddress(uint64_t address) {
        std::ostringstream oss;
        oss << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(8) << address;
        return oss.str();
    }

    std::string FormatEntryName(int index) {
        std::ostringstream oss;
        oss << "unitdata" << std::setfill('0') << std::setw(3) << index;
        return oss.str();
    }
}

int ScanUnitData(const std::string& isoPath, uint64_t dataOffset, uint64_t dataSize) {
    std::filesystem::create_directory("temp");

    std::vector<UnitDataEntry> previousEntries = LoadUnitDataRefSheet();

    std::ofstream refSheet("temp/unitdataRefSheet", std::ios::out | std::ios::trunc);
    if (!refSheet.is_open()) {
        std::cout << "Error: not possible to create temp/unitdataRefSheet." << std::endl;
        return 0;
    }

    std::ifstream iso(isoPath, std::ios::binary);
    if (!iso.is_open()) {
        std::cout << "Error: not possible to reopen the ISO for scanning." << std::endl;
        return 0;
    }

    std::cout << "Starting scan for UNITSEEK in DATA3.DAT (" << dataSize << " bytes)..." << std::endl;

    // Buffer it, it's constantly missing the last bytes 
    std::vector<uint8_t> buffer(CHUNK_SIZE + UNIT_SIG_SIZE);
    size_t leftover = 0;
    uint64_t bufferBaseAddress = 0;
    uint64_t bytesConsumed = 0;

    ScanState state = ScanState::SearchingUnit;
    int unitCounter = 0;

    while (bytesConsumed < dataSize) {
        uint64_t remainingInFile = dataSize - bytesConsumed;
        size_t toRead = static_cast<size_t>(std::min<uint64_t>(CHUNK_SIZE, remainingInFile));

        iso.seekg(static_cast<std::streamoff>(dataOffset + bytesConsumed));
        iso.read(reinterpret_cast<char*>(buffer.data() + leftover), toRead);

        size_t validBytes = leftover + toRead;
        bytesConsumed += toRead;

        size_t pos = 0;

        if (validBytes >= UNIT_SIG_SIZE) {
            size_t scanLimit = validBytes - UNIT_SIG_SIZE;

            for (; pos <= scanLimit; pos += STEP) {
                uint64_t globalAddress = bufferBaseAddress + pos;

                if (state == ScanState::SearchingUnit) {
                    if (MatchesSignature(buffer.data() + pos, UNITSEEK_SIGNATURE, UNIT_SIG_SIZE)) {
                        ++unitCounter;
                        std::string name = FormatEntryName(unitCounter);
                        std::string addressStr = FormatAddress(globalAddress);

                        bool keepEdited = std::any_of(previousEntries.begin(), previousEntries.end(), [&](const UnitDataEntry& previous) {
                            return previous.edited && previous.name == name && previous.address == globalAddress;
                            });
                        refSheet << name << " = " << addressStr << (keepEdited ? " (edited)" : "") << "\n";
                        std::cout << name << " found at: " << addressStr << std::endl;

                        state = ScanState::SearchingEndc;
                    }
                }
                else {
                    if (MatchesSignature(buffer.data() + pos, ENDC_SIGNATURE, ENDC_SIG_SIZE)) {
                        state = ScanState::SearchingUnit;
                    }
                }
            }
        }

        leftover = validBytes - pos;
        if (leftover > 0) {
            std::memmove(buffer.data(), buffer.data() + pos, leftover);
        }
        bufferBaseAddress += pos;
    }

    refSheet.close();

    std::cout << "Scan completed. " << unitCounter << " unit(s) found." << std::endl;
    std::cout << "References saved to: temp/unitdataRefSheet" << std::endl;

    return unitCounter;
}

std::vector<UnitDataEntry> LoadUnitDataRefSheet(const std::string& path) {
    std::vector<UnitDataEntry> entries;

    std::ifstream file(path);
    if (!file.is_open()) {
        return entries;
    }

    std::string line;
    while (std::getline(file, line)) {
        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }

        std::string name = line.substr(0, eqPos);
        std::string addressStr = line.substr(eqPos + 1);

        auto trim = [](std::string& s) {
            size_t start = s.find_first_not_of(" \t\r\n");
            size_t end = s.find_last_not_of(" \t\r\n");
            s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
            };
        trim(name);
        trim(addressStr);

        try {
            UnitDataEntry entry;
            entry.name = name;
            entry.address = std::stoull(addressStr, nullptr, 16);
            entry.edited = addressStr.find("(edited)") != std::string::npos;
            entries.push_back(entry);
        }
        catch (...) {
            continue;
        }
    }

    return entries;
}

bool MarkUnitDataEdited(uint64_t address, bool edited, const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        return false;
    }

    std::vector<std::string> lines;
    std::string line;
    bool changed = false;
    while (std::getline(in, line)) {
        size_t eqPos = line.find('=');
        if (eqPos != std::string::npos) {
            std::string name = line.substr(0, eqPos);
            std::string rest = line.substr(eqPos + 1);
            size_t tokenStart = rest.find_first_not_of(" \t");
            if (tokenStart != std::string::npos) {
                size_t tokenEnd = rest.find_first_of(" \t\r\n", tokenStart);
                std::string token = rest.substr(tokenStart, tokenEnd == std::string::npos ? std::string::npos : tokenEnd - tokenStart);
                try {
                    if (std::stoull(token, nullptr, 16) == address) {
                        while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) {
                            name.pop_back();
                        }
                        line = name + " = " + token + (edited ? " (edited)" : "");
                        changed = true;
                    }
                }
                catch (...) {
                }
            }
        }
        lines.push_back(line);
    }
    in.close();

    if (!changed) {
        return false;
    }

    std::ofstream out(path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    for (const std::string& entryLine : lines) {
        out << entryLine << "\n";
    }
    return out.good();
}

namespace {
    std::string LowerCopy(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        return s;
    }

    bool IsNameRefFile(const std::filesystem::path& p) {
        std::string stem = LowerCopy(p.stem().string());
        return stem == "unitdatanameref";
    }

    std::filesystem::path FindNameRefFile(const std::string& preferredPath) {
        namespace fs = std::filesystem;
        std::error_code ec;

        if (fs::is_regular_file(preferredPath, ec)) {
            return preferredPath;
        }

        std::vector<fs::path> roots = { fs::current_path(ec) };
        fs::path parent = roots[0].parent_path();
        if (!parent.empty() && parent != roots[0]) {
            roots.push_back(parent);
        }

        for (const fs::path& root : roots) {
            fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
            fs::recursive_directory_iterator end;
            for (; !ec && it != end; it.increment(ec)) {
                if (it.depth() > 3) {
                    it.disable_recursion_pending();
                    continue;
                }
                std::error_code fileEc;
                if (it->is_regular_file(fileEc) && IsNameRefFile(it->path())) {
                    return it->path();
                }
            }
            ec.clear();
        }
        return {};
    }
}

std::unordered_map<std::string, std::string> LoadUnitDataNameRef(const std::string& path) {
    std::unordered_map<std::string, std::string> names;

    std::filesystem::path found = FindNameRefFile(path);
    if (found.empty()) {
        std::cout << "Warning: unitdataNameRef not found." << std::endl;
        return names;
    }

    std::ifstream file(found);
    if (!file.is_open()) {
        return names;
    }

    auto trim = [](std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        size_t end = s.find_last_not_of(" \t\r\n");
        s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
        };

    std::string line;
    bool firstLine = true;
    while (std::getline(file, line)) {
        if (firstLine && line.size() >= 3 && static_cast<uint8_t>(line[0]) == 0xEF && static_cast<uint8_t>(line[1]) == 0xBB && static_cast<uint8_t>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        firstLine = false;

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            continue;
        }
        std::string name = line.substr(0, eqPos);
        std::string value = line.substr(eqPos + 1);
        trim(name);
        trim(value);
        if (!name.empty()) {
            names[name] = value;
        }
    }

    std::cout << "Loaded " << names.size() << " unitdata name(s) from " << found.string() << std::endl;
    return names;
}