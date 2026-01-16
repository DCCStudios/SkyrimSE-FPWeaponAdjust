#pragma once

#include "SKSEMenuFramework.h"
#include "WeaponAdjust.h"

// Menu integration with SKSE Menu Framework
namespace Menu
{
	// Register with SKSE Menu Framework
	void Register();
	
	// Animation event overlay window interface
	inline MENU_WINDOW overlayWindow{ nullptr };
	
	// Main render callback for SKSE Menu Framework
	void __stdcall Render();
	
	// Check if SKSE Menu Framework menu is currently open (no vanilla menus pausing)
	// This is used by WeaponAdjust to skip the baseline transform fix when only the
	// SKSE Menu Framework overlay is open (since it doesn't pause animations)
	bool IsSKSEMenuFrameworkMenuOpen();
	
	// Internal state
	namespace State
	{
		// Simple flag tracking if menu is currently being rendered
		// Set to true at start of Render(), set to false when closed
		inline volatile bool menuCurrentlyOpen{ false };
		
		// Timestamp of last render for timeout-based detection
		inline std::chrono::steady_clock::time_point lastRenderTime{};
		
		// Legacy atomic flags (kept for compatibility)
		inline std::atomic<bool> menuRenderedThisFrame{ false };
		inline std::atomic<uint64_t> lastMenuRenderFrame{ 0 };
		
		// Current editing mode
		enum class EditMode
		{
			WeaponType,      // Editing based on weapon type (standard or custom)
			SpecificWeapon   // Editing specific weapon by EditorID
		};
		
		inline EditMode currentEditMode{ EditMode::WeaponType };
		
		// Selected weapon type for editing (standard types)
		inline RE::WEAPON_TYPE selectedWeaponType{ RE::WEAPON_TYPE::kHandToHandMelee };
		
		// Selected custom weapon type (if non-empty, use this instead of selectedWeaponType)
		inline std::string selectedCustomTypeName;
		
		// Check if editing a custom weapon type
		inline bool IsEditingCustomType() { return !selectedCustomTypeName.empty(); }
		
		// Current specific weapon EditorID
		inline std::string currentSpecificWeaponID;
		
		// Current stance for editing
		extern Stance selectedStance;
		
		// Current offset variant being edited (Normal/Sneak/Jump)
		inline OffsetVariant editingVariant{ OffsetVariant::Normal };
		
		// Legacy accessor for compatibility
		inline bool editingSneakOffset{ false };  // Deprecated, use editingVariant
		
		// Load specific weapon checkbox state
		extern bool loadSpecificWeaponForEditing;
		
		// Copy dialog state
		inline bool showCopyVariantDialog{ false };      // Copy between offset variants
		inline bool showCopyWeaponTypeDialog{ false };   // Copy between weapon types
		inline OffsetVariant copySourceVariant{ OffsetVariant::Normal };
		inline OffsetVariant copyTargetVariant{ OffsetVariant::Normal };
		inline RE::WEAPON_TYPE copySourceWeaponType{ RE::WEAPON_TYPE::kHandToHandMelee };
		inline RE::WEAPON_TYPE copyTargetWeaponType{ RE::WEAPON_TYPE::kHandToHandMelee };
		inline std::string copySourceCustomType;
		inline std::string copyTargetCustomType;
		inline bool copyConfirmationPending{ false };    // Waiting for user to confirm
	}
	
	// Draw helper functions
	void DrawHeader();
	void DrawWeaponInfo();
	void DrawModeSelector();
	void DrawOffsetEditor(WeaponOffset& offset, const char* label);
	void DrawWeaponTypeSelector();
	void DrawSpecificWeaponPanel();
	void DrawSaveLoadButtons();
	void DrawPresetList();
	void DrawActionBlendSettings();
	void DrawBlendSettings();
	void DrawStanceSelector();
	
	// Offset adjustment slider with custom step
	bool OffsetSlider(const char* label, float* value, float min, float max, float step, const char* format);
	
	// Copy operations
	void DrawCopyButtons();
	void DrawCopyVariantDialog();
	void DrawCopyWeaponTypeDialog();
	
	// Animation event overlay render callback
	void __stdcall RenderOverlay();
}

