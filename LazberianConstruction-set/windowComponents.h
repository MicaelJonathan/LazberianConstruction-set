#pragma once
#include <wx/wx.h>
#include <wx/splitter.h>
#include <wx/notebook.h>
#include <wx/treectrl.h>
#include <wx/choice.h>
#include <wx/statbmp.h>
#include <wx/listbox.h>
#include <wx/checklst.h>
#include <wx/spinctrl.h>
#include <wx/grid.h>
#include <wx/statbox.h>
#include <array>
#include <cstdint>
#include <vector>

#include "UnitGroupScanner.h"
#include "ReferenceTables.h"
#include "ItemRecordReader.h"
#include "ItemFieldSpecs.h"
#include "UnitRecordReader.h"
#include "UnitFieldSpecs.h"
#include "GrowthRecordReader.h"
#include "GrowthFieldSpecs.h"
#include "ClassRecordReader.h"
#include "ClassFieldSpecs.h"
#include "ClassWeaponTypes.h"
#include "GrowthBracket.h"
#include "LearnedSkills.h"
#include "TerrainTables.h"
#include "UnitDataDuplicates.h"
#include "SupportRecordReader.h"

/* Main components, add new features as the editor develops. */

class MainFrame : public wxFrame {
public:
	MainFrame();

private:
	wxSplitterWindow* m_splitter = nullptr;
	wxTreeCtrl* m_tree = nullptr;
	wxNotebook* m_notebook = nullptr;
	wxPanel* m_unitDataPanel = nullptr;
	wxPanel* m_itemsDataPanel = nullptr;
	wxPanel* m_classesDataPanel = nullptr;

	wxChoice* m_characterChoice = nullptr;
	wxStaticBitmap* m_portraitBitmap = nullptr;

	enum class UnitStatField { Level, Hp, Strength, Speed, Luck, Defense, Magic, Count };
	wxSpinCtrl* m_unitStatSpin[static_cast<size_t>(UnitStatField::Count)] = {};
	wxChoice* m_mainhandChoice = nullptr;
	wxChoice* m_offhandChoice = nullptr;


	wxSpinCtrl* m_characterIdSpin = nullptr;
	wxSpinCtrl* m_textIdSpin = nullptr;
	wxSpinCtrl* m_portraitIdSpin = nullptr;
	wxChoice* m_unitClassIdChoice = nullptr;
	wxSpinCtrl* m_mountHpSpin = nullptr;
	wxSpinCtrl* m_mountMaxHpSpin = nullptr;
	uint16_t m_unitClassChoiceUnknownId = 0;


	enum class UnitGrowthStatField { Hp, Str, Def, Spd, Mag, Count };
	wxSpinCtrl* m_growthStatSpin[static_cast<size_t>(UnitGrowthStatField::Count)] = {};
	wxStaticText* m_statsGrowthStatusLabel = nullptr;
	wxChoice* m_growthBracketChoice = nullptr;
	wxChoice* m_learnedSkillChoice[LEARNED_SKILL_SLOT_COUNT] = {};
	wxSpinCtrl* m_learnedLevelSpin[LEARNED_SKILL_SLOT_COUNT] = {};
	uint8_t m_learnedSkillUnknownId[LEARNED_SKILL_SLOT_COUNT] = {};
	bool m_currentGrowthValid = false;


	wxSpinCtrl* m_proficiencySpin[static_cast<size_t>(WeaponCategory::Count)] = {};

	wxSpinCtrl* m_growthProficiencySpin[static_cast<size_t>(GrowthProficiencyCategory::Count)] = {};
	wxStaticText* m_profGrowthStatusLabel = nullptr;

	wxCheckListBox* m_unitSkillsCheckList = nullptr;
	std::vector<int> m_unitSkillsCheckListToId;

	wxChoice* m_inventoryItemChoice[UNIT_INVENTORY_SLOT_COUNT] = {};
	wxSpinCtrl* m_inventoryDurabilitySpin[UNIT_INVENTORY_SLOT_COUNT] = {};
	wxCheckBox* m_inventoryLockedCheck[UNIT_INVENTORY_SLOT_COUNT] = {};
	wxCheckBox* m_inventoryDroppedCheck[UNIT_INVENTORY_SLOT_COUNT] = {};

	wxButton* m_saveUnitButton = nullptr;
	int m_currentCharacterIndex = -1;
	uint16_t m_loadedCharacterId = 0;

	// Class Editor
	wxChoice* m_classChoice = nullptr;
	int m_currentClassIndex = -1;


	enum class ClassStatField { Hp, Strength, Speed, Defense, Magic, Move, Experience, Count };
	wxSpinCtrl* m_classStatSpin[static_cast<size_t>(ClassStatField::Count)] = {};
	wxChoice* m_classMountChoice = nullptr;
	wxChoice* m_classTypeChoice = nullptr;
	wxChoice* m_classMovementChoice = nullptr;


	enum class ClassGrowthField { Hp, Strength, Speed, Defense, Magic, Count };
	wxSpinCtrl* m_classGrowthSpin[static_cast<size_t>(ClassGrowthField::Count)] = {};
	wxSpinCtrl* m_classCapSpin[static_cast<size_t>(WeaponCategory::Count)] = {};


	wxCheckListBox* m_classWeaponTypesCheckList = nullptr;
	wxCheckListBox* m_classShieldTypesCheckList = nullptr;
	wxCheckListBox* m_classSkillsCheckList = nullptr;
	std::vector<int> m_classSkillsCheckListToId;

	wxButton* m_saveClassButton = nullptr;

	// Class editor: movement editing
	wxStaticText* m_movementInfoLabel = nullptr;
	wxGrid* m_movementCostGrid = nullptr;
	wxButton* m_saveMovementButton = nullptr;
	std::array<uint8_t, TERRAIN_KIND_COUNT> m_movementCosts{};
	int m_movementTypeShown = -1;

	// Terrain global editing
	wxPanel* m_terrainPanel = nullptr;
	wxGrid* m_terrainKindGrid = nullptr;
	wxButton* m_saveTerrainButton = nullptr;
	std::array<TerrainKind, TERRAIN_KIND_COUNT> m_terrainKinds{};
	mutable std::vector<std::string> m_terrainNames;

	// Items Editor
	wxChoice* m_itemChoice = nullptr;
	wxStaticBitmap* m_itemIconBitmap = nullptr;
	wxSpinCtrl* m_itemStatSpin[static_cast<size_t>(ItemNumericField::Count)] = {};
	wxChoice* m_durabilityChoice = nullptr;
	wxChoice* m_effectRateChoice = nullptr;
	std::vector<int> m_effectRateChoiceToId; // -1 = none
	wxSpinCtrl* m_effectRateValueSpin = nullptr;
	wxCheckListBox* m_itemEffectsCheckList = nullptr;
	std::vector<int> m_itemEffectsCheckListToId;
	wxButton* m_saveItemButton = nullptr;
	int m_currentItemIndex = -1;

	// Unitdata miscellaneous
	wxPanel* m_miscDataPanel = nullptr;
	wxChoice* m_supportChoice = nullptr;
	wxStaticText* m_supportBeneficiaryText = nullptr;
	wxStaticText* m_supportSupporterText = nullptr;
	wxSpinCtrl* m_supportHitSpin = nullptr;
	wxSpinCtrl* m_supportUnknownSpin = nullptr;
	wxButton* m_saveSupportButton = nullptr;
	std::vector<SupportRecord> m_supportRecords;
	int m_currentSupportIndex = -1;

	wxString m_isoPath;
	uint64_t m_dataOffset = 0; // Treat DATA3.DAT as point 0
	uint64_t m_dataSize = 0;

	// 0 = Japanese original, 1 = Aethin 2.3 patch english (default) 
	int m_languageUsed = 1;

	UnitGroup m_currentGroup;
	ReferenceTables m_referenceTables;

	void CreateMenuBar();
	void CreateStatusBarInfo();
	void CreateLayout();
	void CreateAccelerators();

	wxTreeCtrl* CreateNavigationTree(wxWindow* parent);
	wxNotebook* CreateEditorNotebook(wxWindow* parent);
	wxPanel* CreateUnitDataPanel(wxWindow* parent);
	wxPanel* CreateItemsDataPanel(wxWindow* parent);
	wxPanel* CreateClassesDataPanel(wxWindow* parent);
	wxPanel* CreateMiscDataPanel(wxWindow* parent);
	wxPanel* CreateTerrainPanel(wxWindow* parent);

	wxString DescribeTerrainKind(uint32_t terrainId) const;
	void LoadTerrainKinds();
	void SaveTerrainKinds();
	void LoadMovementCostsForType(int movementType);
	void SaveMovementCosts();
	void RefreshTerrainEditors();

	void PopulateUnitDataTree();

	void LoadCharacterIntoPanel(size_t indexInGroup);

	void SaveCurrentCharacter();

	void UpdatePortraitPreview(uint32_t portraitId);

	void UpdateNamePreview();

	void LoadClassIntoPanel(int indexInClassesList);

	void SaveCurrentClass();

	void PopulateItemCatalogChoice(wxChoice* choice);

	int FindItemChoiceIndexForId(uint32_t itemId) const;

	wxString DescribeItemId(uint32_t itemId) const;

	void RebuildUnitClassChoice(uint16_t currentClassId);

	uint16_t GetSelectedUnitClassId() const;

	void LoadItemIntoPanel(int indexInItemsList);

	void SaveCurrentItem();

	void LoadSupportTable();

	void LoadSupportIntoPanel(int indexInSupportList);

	void SaveCurrentSupport();

	wxString DescribeCharacterId(uint16_t characterId) const;

	// Event Handlers
	void OnOpenFile(wxCommandEvent& event);
	void OnExit(wxCommandEvent& event);
	void OnAbout(wxCommandEvent& event);
	void OnToggleConsole(wxCommandEvent& event);
	void OnUnitDataTreeSelectionChanged(wxTreeEvent& event);
	void OnCharacterChoiceChanged(wxCommandEvent& event);
	void OnSaveUnitClicked(wxCommandEvent& event);
	void OnPortraitIdChanged(wxCommandEvent& event);
	void OnTextIdChanged(wxCommandEvent& event);
	void OnClassChoiceChanged(wxCommandEvent& event);
	void OnSaveClassClicked(wxCommandEvent& event);
	void OnLanguageChanged(wxCommandEvent& event);
	void OnItemChoiceChanged(wxCommandEvent& event);
	void OnSaveItemClicked(wxCommandEvent& event);
	void OnEffectRateChoiceChanged(wxCommandEvent& event);
	void OnSupportChoiceChanged(wxCommandEvent& event);
	void OnSaveSupportClicked(wxCommandEvent& event);
	void OnExportProject(wxCommandEvent& event);
	void OnImportProject(wxCommandEvent& event);
	void OnDuplicateEditedUnitData(wxCommandEvent& event);

	enum {
		ID_OpenFile = wxID_HIGHEST + 1,
		ID_ToggleConsole,
		ID_LangJapanese,
		ID_LangEnglish,
		ID_ExportProject,
		ID_ImportProject,
		ID_DuplicateUnitData,
	};

};