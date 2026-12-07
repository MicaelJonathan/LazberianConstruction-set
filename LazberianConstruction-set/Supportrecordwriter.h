#pragma once
#include <cstdint>
#include <string>
#include "SupportRecordReader.h"

bool WriteSupportRecord(const std::string& isoPath, uint64_t dataOffset, int languageUsed, size_t index, const SupportRecord& record);