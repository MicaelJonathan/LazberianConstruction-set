#pragma once
#include <cstdint>
#include <string>
#include <array>

inline constexpr uint32_t CLASS_WEAPON_TYPES_BYTE_OFFSET = 8;
inline constexpr int CLASS_WEAPON_TYPES_BIT_OFFSET = 4;
inline constexpr int CLASS_WEAPON_TYPES_BIT_WIDTH = 18;

inline const std::array<const char*, CLASS_WEAPON_TYPES_BIT_WIDTH> ClassWeaponTypeNames = {
    "Knife", "Sword", "Blade", "Mace", "Spear", "Lance", "Fork", "Axe", "Bow",
    "Crossbow", "Ballista", "Fire", "Thunder", "Wind", "Holy", "Dark", "Holy Healing Toggle", "Dark Healing Toggle"
};

inline constexpr uint32_t CLASS_SHIELD_TYPES_BYTE_OFFSET = 27;
inline constexpr int CLASS_SHIELD_TYPES_BIT_OFFSET = 4;
inline constexpr int CLASS_SHIELD_TYPES_BIT_WIDTH = 3;

inline const std::array<const char*, CLASS_SHIELD_TYPES_BIT_WIDTH> ClassShieldTypeNames = {
    "Small shield", "Medium shield", "Large shield"
};

uint32_t ReadClassWeaponTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId);

bool WriteClassWeaponTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId, uint32_t mask);


uint32_t ReadClassShieldTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId);

bool WriteClassShieldTypeMask(const std::string& isoPath, uint64_t dataOffset, int languageUsed, uint32_t classId, uint32_t mask);