#include "Menu.h"
#include "Settings.h"

namespace Menu
{
	// Internal state
	namespace State
	{
		Stance selectedStance{ Stance::Neutral };
		bool loadSpecificWeaponForEditing{ false };
		bool initialized{ false };
	}
	
	// Initialize state from settings (called once)
	void InitializeStateFromSettings()
	{
		if (State::initialized) return;
		
		auto* settings = Settings::GetSingleton();
		
		// Restore last edited weapon type
		State::selectedWeaponType = static_cast<RE::WEAPON_TYPE>(settings->lastEditedWeaponType);
		State::selectedStance = static_cast<Stance>(settings->lastEditedStance);
		
		// Restore editing variant from saved state
		if (settings->lastEditedSprinting) {
			State::editingVariant = OffsetVariant::Sprint;
		} else if (settings->lastEditedJumping) {
			State::editingVariant = OffsetVariant::NormalJump;
		} else if (settings->lastEditedSneaking) {
			State::editingVariant = OffsetVariant::Sneak;
		} else {
			State::editingVariant = OffsetVariant::Normal;
		}
		
		State::initialized = true;
		logger::info("Menu state initialized from settings: weaponType={}, stance={}, variant={}",
			settings->lastEditedWeaponType, settings->lastEditedStance, static_cast<int>(State::editingVariant));
	}
	
	// Save current editing state to settings
	void SaveStateToSettings()
	{
		auto* settings = Settings::GetSingleton();
		settings->lastEditedWeaponType = static_cast<int>(State::selectedWeaponType);
		settings->lastEditedStance = static_cast<int>(State::selectedStance);
		settings->lastEditedSneaking = (State::editingVariant == OffsetVariant::Sneak || State::editingVariant == OffsetVariant::SneakJump);
		settings->lastEditedJumping = (State::editingVariant == OffsetVariant::NormalJump || State::editingVariant == OffsetVariant::SneakJump);
		settings->lastEditedSprinting = (State::editingVariant == OffsetVariant::Sprint);
	}
	
	void Register()
	{
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::warn("SKSE Menu Framework is not installed - menu will not be available");
			return;
		}
		
		SKSEMenuFramework::SetSection("FP Weapon Adjust");
		SKSEMenuFramework::AddSectionItem("Position Adjust", Render);
		
		// Register the animation event overlay window
		overlayWindow = SKSEMenuFramework::AddWindow(RenderOverlay);
		
		logger::info("Menu registered with SKSE Menu Framework");
	}
	
	bool IsSKSEMenuFrameworkMenuOpen()
	{
		// Simple check: if menu was rendered within last 200ms, it's open
		// This handles the async timing between Render() and game update hooks
		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration<float>(now - State::lastRenderTime).count();
		
		// Consider menu open if rendered within last 200ms (accounts for low framerates)
		return elapsed < 0.2f;
	}
	
	void __stdcall Render()
	{
		// Mark that SKSE Menu Framework menu is being rendered this frame
		// This is used by WeaponAdjust to disable the baseline transform fix
		// and allow live adjustments while the menu is open
		State::lastRenderTime = std::chrono::steady_clock::now();
		State::menuCurrentlyOpen = true;
		State::menuRenderedThisFrame.store(true);
		
		// Debug: Log first render to confirm menu is being called
		static bool firstRender = true;
		if (firstRender) {
			logger::info("SKSE Menu Framework Render() called for first time");
			RE::DebugNotification("FPWA Menu Render() active");
			firstRender = false;
		}
		
		// Initialize state from settings on first render
		InitializeStateFromSettings();
		
		DrawHeader();
		ImGui::Separator();
		
		DrawWeaponInfo();
		ImGui::Separator();
		
		DrawModeSelector();
		ImGui::Separator();
		
		// Draw appropriate editor based on mode
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		if (State::currentEditMode == State::EditMode::WeaponType) {
			DrawWeaponTypeSelector();
			ImGui::Separator();
			
			// Stance selector if available
			if (manager->IsStancesNGAvailable()) {
				DrawStanceSelector();
				ImGui::Separator();
			}
			
			// Offset variant selector (Normal/Sneak/Jump)
			{
				ImGui::Text("Offset Variant:");
				ImGui::SameLine();
				
				// Show current player state
				bool currentlySneaking = manager->IsSneaking();
				bool currentlyJumping = manager->IsJumping();
				if (currentlyJumping) {
					ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "[In Air]");
				} else if (currentlySneaking) {
					ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.8f, 1.0f), "[Sneaking]");
				} else {
					ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "[Normal]");
				}
				
				// Variant combo box
				const char* variantNames[] = { "Normal", "Sneak", "Normal Jump", "Sneak Jump", "Sprint" };
				int variantIndex = static_cast<int>(State::editingVariant);
				if (ImGui::Combo("##VariantSelector", &variantIndex, variantNames, 5)) {
					State::editingVariant = static_cast<OffsetVariant>(variantIndex);
					SaveStateToSettings();
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Select which offset variant to edit:\n- Normal: Grounded, not sneaking\n- Sneak: Grounded, sneaking\n- Normal Jump: Jumping while not sneaking\n- Sneak Jump: Jumping while sneaking\n- Sprint: While sprinting");
				}
				
				ImGui::SameLine();
				bool currentlySprinting = manager->IsSprintingForOffset();
				if (ImGui::Button("Match State")) {
					if (currentlySprinting) {
						State::editingVariant = OffsetVariant::Sprint;
					} else if (currentlyJumping && currentlySneaking) {
						State::editingVariant = OffsetVariant::SneakJump;
					} else if (currentlyJumping) {
						State::editingVariant = OffsetVariant::NormalJump;
					} else if (currentlySneaking) {
						State::editingVariant = OffsetVariant::Sneak;
					} else {
						State::editingVariant = OffsetVariant::Normal;
					}
					SaveStateToSettings();
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Set editing variant to match your current state");
				}
				
				// Show blend factors
				ImGui::Text("Blend: Sneak %.0f%% | Jump %.0f%%", 
					manager->GetCurrentSneakBlendFactor() * 100.0f,
					manager->GetCurrentJumpBlendFactor() * 100.0f);
				
				// Copy buttons
				DrawCopyButtons();
				
				ImGui::Separator();
			}
			
			// Get offset based on whether we're editing a custom type or standard type
			// Pass true for editing mode to create stance-specific entry instead of falling back to Neutral
			WeaponOffset* offset = nullptr;
			std::string typeName;
			if (State::IsEditingCustomType()) {
				offset = &manager->GetCustomWeaponTypeOffset(State::selectedCustomTypeName, State::selectedStance, State::editingVariant, true);
				typeName = State::selectedCustomTypeName;
			} else {
				offset = &manager->GetWeaponTypeOffset(State::selectedWeaponType, State::selectedStance, State::editingVariant, true);
				typeName = WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
			}
			const char* variantSuffix = "";
			if (State::editingVariant == OffsetVariant::Sneak) variantSuffix = " [SNEAK]";
			else if (State::editingVariant == OffsetVariant::NormalJump) variantSuffix = " [JUMP]";
			else if (State::editingVariant == OffsetVariant::SneakJump) variantSuffix = " [SNEAK JUMP]";
			else if (State::editingVariant == OffsetVariant::Sprint) variantSuffix = " [SPRINT]";
			std::string label = typeName + " (" + GetStanceName(State::selectedStance) + ")" + variantSuffix;
			DrawOffsetEditor(*offset, label.c_str());
		} else {
			DrawSpecificWeaponPanel();
			ImGui::Separator();
			
			// Stance selector if available
			if (manager->IsStancesNGAvailable()) {
				DrawStanceSelector();
				ImGui::Separator();
			}
			
			// Offset variant selector (also for specific weapons)
			{
				ImGui::Text("Offset Variant:");
				ImGui::SameLine();
				
				bool currentlySneaking = manager->IsSneaking();
				bool currentlyJumping = manager->IsJumping();
				if (currentlyJumping) {
					ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "[In Air]");
				} else if (currentlySneaking) {
					ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.8f, 1.0f), "[Sneaking]");
				} else {
					ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "[Normal]");
				}
				
				const char* variantNames[] = { "Normal", "Sneak", "Normal Jump", "Sneak Jump", "Sprint" };
				int variantIndex = static_cast<int>(State::editingVariant);
				if (ImGui::Combo("##VariantSelectorSpecific", &variantIndex, variantNames, 5)) {
					State::editingVariant = static_cast<OffsetVariant>(variantIndex);
					SaveStateToSettings();
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Select which offset variant to edit:\n- Normal: Grounded, not sneaking\n- Sneak: Grounded, sneaking\n- Normal Jump: Jumping while not sneaking\n- Sneak Jump: Jumping while sneaking\n- Sprint: While sprinting");
				}
				
				ImGui::SameLine();
				bool specificCurrentlySprinting = manager->IsSprintingForOffset();
				if (ImGui::Button("Match State##specific")) {
					if (specificCurrentlySprinting) {
						State::editingVariant = OffsetVariant::Sprint;
					} else if (currentlyJumping && currentlySneaking) {
						State::editingVariant = OffsetVariant::SneakJump;
					} else if (currentlyJumping) {
						State::editingVariant = OffsetVariant::NormalJump;
					} else if (currentlySneaking) {
						State::editingVariant = OffsetVariant::Sneak;
					} else {
						State::editingVariant = OffsetVariant::Normal;
					}
					SaveStateToSettings();
				}
				
				ImGui::Text("Blend: Sneak %.0f%% | Jump %.0f%% | Sprint %.0f%%", 
					manager->GetCurrentSneakBlendFactor() * 100.0f,
					manager->GetCurrentJumpBlendFactor() * 100.0f,
					manager->GetCurrentSprintBlendFactor() * 100.0f);
				
				ImGui::Separator();
			}
			
			if (!State::currentSpecificWeaponID.empty()) {
				WeaponOffset& offset = manager->GetSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant);
				const char* variantSuffix = "";
				if (State::editingVariant == OffsetVariant::Sneak) variantSuffix = " [SNEAK]";
				else if (State::editingVariant == OffsetVariant::NormalJump) variantSuffix = " [JUMP]";
				else if (State::editingVariant == OffsetVariant::SneakJump) variantSuffix = " [SNEAK JUMP]";
				else if (State::editingVariant == OffsetVariant::Sprint) variantSuffix = " [SPRINT]";
				std::string label = State::currentSpecificWeaponID + " (" + GetStanceName(State::selectedStance) + ")" + variantSuffix;
				DrawOffsetEditor(offset, label.c_str());
			}
		}
		
		ImGui::Separator();
		DrawSaveLoadButtons();
		
		if (ImGui::CollapsingHeader("Blend Settings")) {
			DrawBlendSettings();
		}
		
		if (ImGui::CollapsingHeader("Action Blending")) {
			DrawActionBlendSettings();
		}
		
		if (ImGui::CollapsingHeader("Saved Presets")) {
			DrawPresetList();
		}
		
		// Render copy dialogs (modal popups)
		DrawCopyVariantDialog();
		DrawCopyWeaponTypeDialog();
	}
	
	void DrawStanceSelector()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("Stance:");
		ImGui::SameLine();
		
		// Show current detected stance
		Stance currentStance = manager->GetCurrentStance();
		ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "[Current: %s]", GetStanceName(currentStance));
		
		// Stance dropdown
		if (ImGui::BeginCombo("##StanceSelector", GetStanceName(State::selectedStance))) {
			for (int i = 0; i < static_cast<int>(Stance::COUNT); ++i) {
				Stance stance = static_cast<Stance>(i);
				bool isSelected = (State::selectedStance == stance);
				
				// Mark if this stance has custom offsets (check all 4 variants)
				bool hasNormalOffset = false;
				bool hasSneakOffset = false;
				bool hasNormalJumpOffset = false;
				bool hasSneakJumpOffset = false;
				if (State::currentEditMode == State::EditMode::WeaponType) {
					if (State::IsEditingCustomType()) {
						hasNormalOffset = manager->HasCustomWeaponTypeOffset(State::selectedCustomTypeName, stance, OffsetVariant::Normal);
						hasSneakOffset = manager->HasCustomWeaponTypeOffset(State::selectedCustomTypeName, stance, OffsetVariant::Sneak);
						hasNormalJumpOffset = manager->HasCustomWeaponTypeOffset(State::selectedCustomTypeName, stance, OffsetVariant::NormalJump);
						hasSneakJumpOffset = manager->HasCustomWeaponTypeOffset(State::selectedCustomTypeName, stance, OffsetVariant::SneakJump);
					} else {
						hasNormalOffset = manager->HasWeaponTypeOffset(State::selectedWeaponType, stance, OffsetVariant::Normal);
						hasSneakOffset = manager->HasWeaponTypeOffset(State::selectedWeaponType, stance, OffsetVariant::Sneak);
						hasNormalJumpOffset = manager->HasWeaponTypeOffset(State::selectedWeaponType, stance, OffsetVariant::NormalJump);
						hasSneakJumpOffset = manager->HasWeaponTypeOffset(State::selectedWeaponType, stance, OffsetVariant::SneakJump);
					}
				} else if (!State::currentSpecificWeaponID.empty()) {
					hasNormalOffset = manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, stance, OffsetVariant::Normal);
					hasSneakOffset = manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, stance, OffsetVariant::Sneak);
					hasNormalJumpOffset = manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, stance, OffsetVariant::NormalJump);
					hasSneakJumpOffset = manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, stance, OffsetVariant::SneakJump);
				}
				
				std::string displayName = GetStanceName(stance);
				// Build suffix showing which variants exist: * = normal, S = sneak, J = normal jump, SJ = sneak jump
				std::string suffix;
				if (hasNormalOffset) suffix += "*";
				if (hasSneakOffset) suffix += "S";
				if (hasNormalJumpOffset) suffix += "J";
				if (hasSneakJumpOffset) suffix += "sj";
				if (!suffix.empty()) {
					displayName += " " + suffix;
				}
				
				if (ImGui::Selectable(displayName.c_str(), isSelected)) {
					State::selectedStance = stance;
					SaveStateToSettings();
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Select stance for editing. Stances with offsets are marked with *");
		}
		
		ImGui::SameLine();
		if (ImGui::Button("Use Current")) {
			State::selectedStance = currentStance;
			SaveStateToSettings();
		}
	}
	
	// Action type enum for trigger selection
	enum class ActionTriggerType { Attack, PowerAttack, Bow, Magic, Block, ShieldBash, Sprint, Recoil, None };
	
	// Helper to draw action blend config with appropriate trigger options
	bool DrawActionBlendConfig(const char* label, ActionBlendConfig& config, ActionTriggerType triggerType = ActionTriggerType::None)
	{
		bool changed = false;
		
		ImGui::PushID(label);
		
		changed |= ImGui::SliderFloat("Blend In##In", &config.blendInSpeed, 0.1f, 30.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed to blend OUT of offset when action starts");
		}
		
		changed |= ImGui::SliderFloat("Blend Out##Out", &config.blendOutSpeed, 0.1f, 30.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed to blend BACK to offset when action ends");
		}
		
		// Curves in compact layout
		if (ImGui::BeginCombo("In Curve##InType", GetBlendTypeName(config.blendInType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				if (ImGui::Selectable(GetBlendTypeName(type), config.blendInType == type)) {
					config.blendInType = type;
					changed = true;
				}
			}
			ImGui::EndCombo();
		}
		
		if (ImGui::BeginCombo("Out Curve##OutType", GetBlendTypeName(config.blendOutType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				if (ImGui::Selectable(GetBlendTypeName(type), config.blendOutType == type)) {
					config.blendOutType = type;
					changed = true;
				}
			}
			ImGui::EndCombo();
		}
		
		changed |= ImGui::SliderFloat("Min Intensity##Min", &config.minIntensity, 0.0f, 1.0f, "%.2f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Minimum offset intensity during this action (0 = fully disabled)");
		}
		
		// Action-specific trigger settings
		if (triggerType != ActionTriggerType::None) {
			ImGui::Spacing();
			ImGui::Text("Blend-Back Trigger:");
			
			const char* currentName = "None (Action End)";
			const char* tooltip = "";
			
			// Build trigger list based on action type
			switch (triggerType) {
			case ActionTriggerType::Attack:
				{
					const char* names[] = { "None (Action End)", "AttackWinStart (Hit)", "AttackWinEnd (Recovery)" };
					BlendBackTrigger triggers[] = { BlendBackTrigger::None, BlendBackTrigger::AttackWinStart, BlendBackTrigger::AttackWinEnd };
					int count = 3;
					
					for (int i = 0; i < count; ++i) {
						if (config.blendBackTrigger == triggers[i]) currentName = names[i];
					}
					
					if (ImGui::BeginCombo("##Trigger", currentName)) {
						for (int i = 0; i < count; ++i) {
							if (ImGui::Selectable(names[i], config.blendBackTrigger == triggers[i])) {
								config.blendBackTrigger = triggers[i];
								changed = true;
							}
						}
						ImGui::EndCombo();
					}
					tooltip = "When to start blending back (regular attacks only):\n- None: Wait for attack to end\n- AttackWinStart: When attack hits (earliest)\n- AttackWinEnd: When recovery starts (recommended)";
				}
				break;
				
			case ActionTriggerType::PowerAttack:
				{
					// Power attacks always use SBF event automatically, but show info
					ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Uses SBF_PowerAttackEndingSoon");
					tooltip = "Power attacks automatically use the State Behavior Framework event\nwhich fires ~0.5 seconds before the power attack ends.\nIf SBF is not installed, falls back to AttackStop.";
				}
				break;
				
			case ActionTriggerType::Bow:
				{
					const char* names[] = { "None (Action End)", "Arrow Release" };
					BlendBackTrigger triggers[] = { BlendBackTrigger::None, BlendBackTrigger::BowRelease };
					int count = 2;
					
					for (int i = 0; i < count; ++i) {
						if (config.blendBackTrigger == triggers[i]) currentName = names[i];
					}
					
					if (ImGui::BeginCombo("##Trigger", currentName)) {
						for (int i = 0; i < count; ++i) {
							if (ImGui::Selectable(names[i], config.blendBackTrigger == triggers[i])) {
								config.blendBackTrigger = triggers[i];
								changed = true;
							}
						}
						ImGui::EndCombo();
					}
					tooltip = "When to start blending back:\n- None: Wait for bow animation to end\n- Arrow Release: When arrowRelease event fires (arrow fired)";
				}
				break;
				
			case ActionTriggerType::Magic:
				{
					const char* names[] = { "None (Action End)", "Spell Fire (Cast Complete)" };
					BlendBackTrigger triggers[] = { BlendBackTrigger::None, BlendBackTrigger::SpellFire };
					int count = 2;
					
					for (int i = 0; i < count; ++i) {
						if (config.blendBackTrigger == triggers[i]) currentName = names[i];
					}
					
					if (ImGui::BeginCombo("##Trigger", currentName)) {
						for (int i = 0; i < count; ++i) {
							if (ImGui::Selectable(names[i], config.blendBackTrigger == triggers[i])) {
								config.blendBackTrigger = triggers[i];
								changed = true;
							}
						}
						ImGui::EndCombo();
					}
					tooltip = "When to start blending back:\n- None: Wait for cast animation to end\n- Spell Fire: When spell is released";
				}
				break;
				
			case ActionTriggerType::Block:
				{
					const char* names[] = { "None (Action End)", "BlockStop", "AttackStop (Parry)" };
					BlendBackTrigger triggers[] = { BlendBackTrigger::None, BlendBackTrigger::BlockStop, BlendBackTrigger::BlockAttackStop };
					int count = 3;
					
					for (int i = 0; i < count; ++i) {
						if (config.blendBackTrigger == triggers[i]) currentName = names[i];
					}
					
					if (ImGui::BeginCombo("##Trigger", currentName)) {
						for (int i = 0; i < count; ++i) {
							if (ImGui::Selectable(names[i], config.blendBackTrigger == triggers[i])) {
								config.blendBackTrigger = triggers[i];
								changed = true;
							}
						}
						ImGui::EndCombo();
					}
					tooltip = "When to start blending back (regular blocking):\n- None: Wait for blocking to end\n- BlockStop: When blockStop event fires\n- AttackStop: When attackStop fires during block (recommended for parry/timed block)";
				}
				break;
				
			case ActionTriggerType::ShieldBash:
				{
					// Shield bash always uses BashStop
					ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Uses bashStop event");
					tooltip = "Shield bash uses the bashStop animation event to trigger blend-back.";
				}
				break;
				
			case ActionTriggerType::Sprint:
				// Sprint uses automatic event detection (EndAnimatedCameraDelta/SprintStop)
				ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Uses EndAnimatedCameraDelta event");
				break;
				
			case ActionTriggerType::Recoil:
				// Recoil uses attackStop event
				{
					const char* recoilTriggers[] = { "None (action end)", "attackStop" };
					int currentIdx = (config.blendBackTrigger == BlendBackTrigger::AttackStop) ? 1 : 0;
					if (ImGui::Combo("Trigger Event##RecoilTrigger", &currentIdx, recoilTriggers, 2)) {
						config.blendBackTrigger = (currentIdx == 1) ? BlendBackTrigger::AttackStop : BlendBackTrigger::None;
						changed = true;
					}
					tooltip = "Precision mod recoil: None waits for recoil to end naturally, attackStop triggers blend-back when the recoil animation completes.";
				}
				break;
				
			default:
				break;
			}
			
			if (tooltip[0] && ImGui::IsItemHovered()) {
				ImGui::SetTooltip("%s", tooltip);
			}
			
			// Show delay slider for actions with configurable triggers
			if (triggerType == ActionTriggerType::Attack || 
			    triggerType == ActionTriggerType::Bow || 
			    triggerType == ActionTriggerType::Magic ||
			    triggerType == ActionTriggerType::Block ||
			    triggerType == ActionTriggerType::Recoil) {
				changed |= ImGui::SliderFloat("Event Delay##Delay", &config.blendBackEventDelay, 0.0f, 1.0f, "%.2f sec");
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Delay after trigger event before blending back");
				}
			}
		}
		
		ImGui::PopID();
		return changed;
	}
	
	void DrawBlendSettings()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		// Pass true for editing mode to create stance-specific entry instead of falling back to Neutral
		WeaponOffset* offset = nullptr;
		if (State::currentEditMode == State::EditMode::WeaponType) {
			if (State::IsEditingCustomType()) {
				offset = &manager->GetCustomWeaponTypeOffset(State::selectedCustomTypeName, State::selectedStance, State::editingVariant, true);
			} else {
				offset = &manager->GetWeaponTypeOffset(State::selectedWeaponType, State::selectedStance, State::editingVariant, true);
			}
		} else if (!State::currentSpecificWeaponID.empty()) {
			offset = &manager->GetSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant);
		}
		
		if (!offset) {
			ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "No offset selected");
			return;
		}
		
		BlendSettings& blend = offset->blend;
		bool changed = false;
		
		const char* variantText = "";
		if (State::editingVariant == OffsetVariant::Sneak) variantText = " (Sneak)";
		else if (State::editingVariant == OffsetVariant::NormalJump) variantText = " (Jump)";
		else if (State::editingVariant == OffsetVariant::SneakJump) variantText = " (Sneak Jump)";
		else if (State::editingVariant == OffsetVariant::Sprint) variantText = " (Sprint)";
		ImGui::TextWrapped("Per-action blend settings for this weapon%s", variantText);
		ImGui::Spacing();
		
		// Attack settings (regular attacks)
		if (ImGui::TreeNodeEx("Attack Blending", ImGuiTreeNodeFlags_DefaultOpen)) {
			ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Regular attacks only");
			changed |= DrawActionBlendConfig("Attack", blend.attack, ActionTriggerType::Attack);
			ImGui::TreePop();
		}
		
		// Power Attack settings
		if (ImGui::TreeNode("Power Attack Blending")) {
			ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Auto-uses SBF event for blend-back");
			changed |= DrawActionBlendConfig("PowerAttack", blend.powerAttack, ActionTriggerType::PowerAttack);
			ImGui::TreePop();
		}
		
		// Block settings
		if (ImGui::TreeNode("Block Blending")) {
			ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Regular blocking (holding block)");
			changed |= DrawActionBlendConfig("Block", blend.block, ActionTriggerType::Block);
			ImGui::TreePop();
		}
		
		// Shield Bash settings
		if (ImGui::TreeNode("Shield Bash Blending")) {
			ImGui::TextColored(ImVec4(0.6f, 0.8f, 1.0f, 1.0f), "Auto-uses bashStop event");
			changed |= DrawActionBlendConfig("ShieldBash", blend.shieldBash, ActionTriggerType::ShieldBash);
			ImGui::TreePop();
		}
		
		// Bow settings
		if (ImGui::TreeNode("Bow Blending")) {
			changed |= DrawActionBlendConfig("Bow", blend.bow, ActionTriggerType::Bow);
			ImGui::TreePop();
		}
		
		// Magic settings
		if (ImGui::TreeNode("Magic Blending")) {
			changed |= DrawActionBlendConfig("Magic", blend.magic, ActionTriggerType::Magic);
			ImGui::TreePop();
		}
		
		// Sprint settings
		if (ImGui::TreeNode("Sprint Blending")) {
			changed |= DrawActionBlendConfig("Sprint", blend.sprint, ActionTriggerType::Sprint);
			ImGui::TreePop();
		}
		
		// Recoil settings (Precision mod)
		if (ImGui::TreeNode("Recoil Blending (Precision)")) {
			changed |= DrawActionBlendConfig("Recoil", blend.recoil, ActionTriggerType::Recoil);
			ImGui::TreePop();
		}
		
		// GPMA settings (Offset Movement Animation - interact animations)
		if (ImGui::TreeNode("GPMA Blending (Interact Animations)")) {
			ImGui::TextDisabled("Blends out offsets during GPMA interact animations");
			
			changed |= ImGui::SliderFloat("Blend Out Speed##GPMAIn", &blend.gpmaBlendInSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend OUT offsets when GPMA animation starts");
			}
			
			changed |= ImGui::SliderFloat("Blend In Speed##GPMAOut", &blend.gpmaBlendOutSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend IN offsets when GPMA animation ends");
			}
			
			if (ImGui::BeginCombo("Curve##GPMAType", GetBlendTypeName(blend.gpmaBlendType))) {
				for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
					BlendType type = static_cast<BlendType>(i);
					if (ImGui::Selectable(GetBlendTypeName(type), blend.gpmaBlendType == type)) {
						blend.gpmaBlendType = type;
						changed = true;
					}
				}
				ImGui::EndCombo();
			}
			
			ImGui::TreePop();
		}
		
		ImGui::Separator();
		
		// Paraglider settings (Loki's Skyrim Paraglider mod)
		if (ImGui::TreeNode("Paraglider Blending")) {
			ImGui::TextDisabled("Blends out offsets while paragliding (Loki's Paraglider mod)");
			
			changed |= ImGui::SliderFloat("Blend Out Speed##ParaIn", &blend.paraglideBlendInSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend OUT offsets when paragliding starts");
			}
			
			changed |= ImGui::SliderFloat("Blend In Speed##ParaOut", &blend.paraglideBlendOutSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend IN offsets when landing");
			}
			
			if (ImGui::BeginCombo("Curve##ParaType", GetBlendTypeName(blend.paraglideBlendType))) {
				for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
					BlendType type = static_cast<BlendType>(i);
					if (ImGui::Selectable(GetBlendTypeName(type), blend.paraglideBlendType == type)) {
						blend.paraglideBlendType = type;
						changed = true;
					}
				}
				ImGui::EndCombo();
			}
			
			ImGui::TreePop();
		}
		
		ImGui::Separator();
		
		// Weapon Inspect settings (1st Person Weapon Check mod)
		if (ImGui::TreeNode("Weapon Inspect Blending")) {
			ImGui::TextDisabled("Blends out offsets during weapon inspection (Weapon Check mod)");
			
			changed |= ImGui::SliderFloat("Blend Out Speed##InspectIn", &blend.weaponInspectBlendInSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend OUT offsets when weapon inspection starts");
			}
			
			changed |= ImGui::SliderFloat("Blend In Speed##InspectOut", &blend.weaponInspectBlendOutSpeed, 0.5f, 20.0f, "%.1f");
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Speed to blend IN offsets when weapon inspection ends");
			}
			
			if (ImGui::BeginCombo("Curve##InspectType", GetBlendTypeName(blend.weaponInspectBlendType))) {
				for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
					BlendType type = static_cast<BlendType>(i);
					if (ImGui::Selectable(GetBlendTypeName(type), blend.weaponInspectBlendType == type)) {
						blend.weaponInspectBlendType = type;
						changed = true;
					}
				}
				ImGui::EndCombo();
			}
			
			ImGui::TreePop();
		}
		
		ImGui::Separator();
		
		// Animation blend settings
		if (ImGui::TreeNode("Animation Blending (Scripted/Idle)")) {
			changed |= ImGui::SliderFloat("Blend In##AnimIn", &blend.animationBlendInSpeed, 0.1f, 50.0f, "%.1f");
			changed |= ImGui::SliderFloat("Blend Out##AnimOut", &blend.animationBlendOutSpeed, 0.1f, 50.0f, "%.1f");
			
			if (ImGui::BeginCombo("Curve##AnimType", GetBlendTypeName(blend.animationBlendType))) {
				for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
					BlendType type = static_cast<BlendType>(i);
					if (ImGui::Selectable(GetBlendTypeName(type), blend.animationBlendType == type)) {
						blend.animationBlendType = type;
						changed = true;
					}
				}
				ImGui::EndCombo();
			}
			
			changed |= ImGui::SliderFloat("Min Intensity##AnimMin", &blend.animationMinIntensity, 0.0f, 1.0f, "%.2f");
			ImGui::TreePop();
		}
		
		ImGui::Separator();
		
		// Equip/Holster blend settings
		ImGui::Text("Equip/Holster Blending:");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Controls how offsets blend in when drawing weapon and blend out when sheathing");
		}
		
		changed |= ImGui::SliderFloat("Equip Speed##Equip", &blend.equipBlendSpeed, 0.5f, 20.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending IN offsets when drawing weapon");
		}
		
		if (ImGui::BeginCombo("Equip Curve##EquipType", GetBlendTypeName(blend.equipBlendType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.equipBlendType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.equipBlendType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		if (ImGui::BeginCombo("Equip Trigger##EquipTrigger", GetEquipTriggerName(blend.equipTrigger))) {
			for (int i = 0; i <= static_cast<int>(EquipTrigger::WeaponDraw); ++i) {
				EquipTrigger trigger = static_cast<EquipTrigger>(i);
				bool isSelected = (blend.equipTrigger == trigger);
				if (ImGui::Selectable(GetEquipTriggerName(trigger), isSelected)) {
					blend.equipTrigger = trigger;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("When to start equip blend:\nState Change: When game state changes to drawn\nBeginWeaponDraw: When draw animation starts\nWeaponDraw: When draw animation completes");
		}
		
		ImGui::Spacing();
		changed |= ImGui::SliderFloat("Holster Speed##Holster", &blend.holsterBlendSpeed, 0.5f, 20.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending OUT offsets when sheathing weapon");
		}
		
		if (ImGui::BeginCombo("Holster Curve##HolsterType", GetBlendTypeName(blend.holsterBlendType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.holsterBlendType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.holsterBlendType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		if (ImGui::BeginCombo("Holster Trigger##HolsterTrigger", GetHolsterTriggerName(blend.holsterTrigger))) {
			for (int i = 0; i <= static_cast<int>(HolsterTrigger::UnequipOut); ++i) {
				HolsterTrigger trigger = static_cast<HolsterTrigger>(i);
				bool isSelected = (blend.holsterTrigger == trigger);
				if (ImGui::Selectable(GetHolsterTriggerName(trigger), isSelected)) {
					blend.holsterTrigger = trigger;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("When to start holster blend:\nState Change: When game state changes to sheathed\nPitchOverrideStart: Early sheathe event\nWeaponSheathe: Sheathe animation event\nUnequip_Out: Unequip animation event");
		}
		
		ImGui::Separator();
		
		// Sneak blend settings
		ImGui::Text("Sneak Blending:");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Controls how offsets blend between normal and sneaking states");
		}
		
		changed |= ImGui::SliderFloat("Sneak Blend Speed##Sneak", &blend.sneakBlendSpeed, 0.5f, 10.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending between normal and sneak offsets");
		}
		
		if (ImGui::BeginCombo("Sneak Curve##SneakType", GetBlendTypeName(blend.sneakBlendType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.sneakBlendType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.sneakBlendType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		ImGui::Separator();
		
		// Jump blend settings
		ImGui::Text("Jump Blending:");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Controls how offsets blend when jumping or falling");
		}
		
		changed |= ImGui::SliderFloat("Jump Blend Speed##Jump", &blend.jumpBlendSpeed, 0.5f, 15.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending into jump offset (usually fast since jumps are quick)");
		}
		
		if (ImGui::BeginCombo("Jump Curve##JumpType", GetBlendTypeName(blend.jumpBlendType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.jumpBlendType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.jumpBlendType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		ImGui::Separator();
		
		// Sprint offset blend settings
		ImGui::Text("Sprint Offset Blending:");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Controls how weapon blends to/from the Sprint offset variant");
		}
		
		// Blend IN (to sprint offset)
		changed |= ImGui::SliderFloat("Blend In Speed##SprintIn", &blend.sprintBlendInSpeed, 0.5f, 15.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending INTO the sprint offset when sprint starts");
		}
		
		if (ImGui::BeginCombo("Blend In Curve##SprintInType", GetBlendTypeName(blend.sprintBlendInType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.sprintBlendInType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.sprintBlendInType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		// Blend OUT (from sprint offset back to normal)
		changed |= ImGui::SliderFloat("Blend Out Speed##SprintOut", &blend.sprintBlendOutSpeed, 0.5f, 15.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending OUT of the sprint offset back to normal when sprint ends");
		}
		
		if (ImGui::BeginCombo("Blend Out Curve##SprintOutType", GetBlendTypeName(blend.sprintBlendOutType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.sprintBlendOutType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.sprintBlendOutType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		ImGui::Separator();
		
		// Stance blend settings
		ImGui::Text("Stance Blending:");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Controls how offsets blend when switching between stances (Stances NG)");
		}
		
		changed |= ImGui::SliderFloat("Stance Blend Speed##Stance", &blend.stanceBlendSpeed, 0.5f, 15.0f, "%.1f");
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Speed of blending between stance offsets when stance changes");
		}
		
		if (ImGui::BeginCombo("Stance Curve##StanceType", GetBlendTypeName(blend.stanceBlendType))) {
			for (int i = 0; i <= static_cast<int>(BlendType::Elastic); ++i) {
				BlendType type = static_cast<BlendType>(i);
				bool isSelected = (blend.stanceBlendType == type);
				if (ImGui::Selectable(GetBlendTypeName(type), isSelected)) {
					blend.stanceBlendType = type;
					changed = true;
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		
		if (changed) {
			manager->MarkDirty();
		}
		
		// Reset blend settings button
		if (ImGui::Button("Reset Blend to Defaults")) {
			blend = BlendSettings{};
			manager->MarkDirty();
		}
	}
	
	void DrawActionBlendSettings()
	{
		auto* settings = Settings::GetSingleton();
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		// Get current offset for per-weapon toggles
		// Pass true for editing mode to create stance-specific entry instead of falling back to Neutral
		WeaponOffset* offset = nullptr;
		std::string typeName;
		if (State::currentEditMode == State::EditMode::WeaponType) {
			if (State::IsEditingCustomType()) {
				offset = &manager->GetCustomWeaponTypeOffset(State::selectedCustomTypeName, State::selectedStance, State::editingVariant, true);
				typeName = State::selectedCustomTypeName;
			} else {
				offset = &manager->GetWeaponTypeOffset(State::selectedWeaponType, State::selectedStance, State::editingVariant, true);
				typeName = WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
			}
		} else if (!State::currentSpecificWeaponID.empty()) {
			offset = &manager->GetSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant);
			typeName = State::currentSpecificWeaponID;
		}
		
		if (!offset) {
			ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "No weapon type selected");
			return;
		}
		
		BlendSettings& blend = offset->blend;
		
		ImGui::TextWrapped("Per-weapon toggles for what actions trigger blend-out for %s.", typeName.c_str());
		ImGui::Spacing();
		
		ImGui::Checkbox("Require Weapon Drawn", &settings->requireWeaponDrawn);
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Global setting: Only apply adjustments when weapon is drawn");
		}
		
		ImGui::Separator();
		ImGui::Text("Blend Out During:");
		
		bool changed = false;
		changed |= ImGui::Checkbox("Melee Attacks", &blend.blendDuringAttack);
		changed |= ImGui::Checkbox("Bow Draw/Fire", &blend.blendDuringBowDraw);
		changed |= ImGui::Checkbox("Spell Casting", &blend.blendDuringSpellCast);
		changed |= ImGui::Checkbox("Blocking", &blend.blendDuringBlock);
		changed |= ImGui::Checkbox("Sprinting", &blend.blendDuringSprint);
		changed |= ImGui::Checkbox("Scripted/Idle Animations", &blend.blendDuringAnimation);
		
		if (changed) {
			manager->MarkDirty();
		}
		
		ImGui::Separator();
		ImGui::Text("Current State:");
		
		// Show current blend states
		float equipBlend = manager->GetCurrentEquipBlendFactor();
		float actionBlend = manager->GetCurrentActionBlendFactor();
		float animBlend = manager->GetCurrentAnimationBlendFactor();
		
		ImGui::Text("Equip Blend: %.2f", equipBlend);
		if (manager->IsWeaponDrawn()) {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "(weapon drawn)");
		} else {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "(sheathed)");
		}
		
		ImGui::Text("Action Blend: %.2f", actionBlend);
		if (manager->IsInAction()) {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "(in action)");
		}
		
		ImGui::Text("Animation Blend: %.2f", animBlend);
		if (manager->IsInAnimation()) {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "(in animation)");
		}
		
		float paraBlend = manager->GetCurrentParaglideBlendFactor();
		if (paraBlend > 0.001f || manager->IsParagliding()) {
			ImGui::Text("Paraglide Blend: %.2f", paraBlend);
			if (manager->IsParagliding()) {
				ImGui::SameLine();
				ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "(paragliding)");
			}
		}
		
		float inspectBlend = manager->GetCurrentWeaponInspectBlendFactor();
		if (inspectBlend > 0.001f || manager->IsWeaponInspecting()) {
			ImGui::Text("Weapon Inspect Blend: %.2f", inspectBlend);
			if (manager->IsWeaponInspecting()) {
				ImGui::SameLine();
				ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "(inspecting)");
			}
		}
		
		float combined = manager->GetCurrentBlendFactor();
		ImGui::Text("Combined: %.2f", combined);
		
		// Animation event debug display
		ImGui::Separator();
		ImGui::Text("Animation Events (Debug):");
		
		AnimEventType lastEvent = manager->GetLastAnimEvent();
		float timeSince = manager->GetTimeSinceLastEvent();
		
		if (lastEvent != AnimEventType::None) {
			ImGui::Text("Last Event: %s (%.1fs ago)", manager->GetAnimEventName(lastEvent), timeSince);
		} else {
			ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Last Event: None");
		}
		
		// Animation event overlay toggle
		ImGui::Spacing();
		if (ImGui::Checkbox("Show Animation Event Overlay", &settings->showAnimEventOverlay)) {
			// Update overlay window visibility
			if (overlayWindow) {
				overlayWindow->IsOpen.store(settings->showAnimEventOverlay || settings->showAnimTimingOverlay);
			}
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Shows all animation events in a corner overlay while playing");
		}
		
		// Animation timing overlay toggle
		if (ImGui::Checkbox("Show Animation Timing Overlay", &settings->showAnimTimingOverlay)) {
			// Update overlay window visibility
			if (overlayWindow) {
				overlayWindow->IsOpen.store(settings->showAnimEventOverlay || settings->showAnimTimingOverlay);
			}
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Shows current action and animation timing (elapsed/duration) in a corner overlay");
		}
		
		// Debug logging toggle
		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();
		if (ImGui::Checkbox("Enable Debug Logging", &settings->debugLogging)) {
			settings->Save();
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Enables detailed logging to Documents/My Games/Skyrim Special Edition/SKSE/FPWeaponAdjust.log\n"
				"Logs animation events, blend states, action transitions, and other debug info.\n"
				"Useful for troubleshooting blend timing issues.");
		}
	}
	
	void DrawHeader()
	{
		auto* settings = Settings::GetSingleton();
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("FP Weapon Position Adjust v1.1.0");
		
		// Warning if Native EditorID Fix is not installed
		if (!settings->nativeEditorIDFixInstalled) {
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
			ImGui::TextWrapped("Warning: Native EditorID Fix not installed! Weapon-specific presets will use FormIDs instead of readable names.");
			ImGui::PopStyleColor();
		}
		
		// Preset selector dropdown
		ImGui::Spacing();
		ImGui::Text("Active Preset:");
		ImGui::SameLine();
		
		std::string activePreset = manager->GetActivePresetName();
		auto availablePresets = manager->GetAvailablePresets();
		
		// If no presets exist, add the default
		if (availablePresets.empty()) {
			availablePresets.push_back("WeaponTypes");
		}
		
		ImGui::PushItemWidth(200);
		if (ImGui::BeginCombo("##PresetSelector", activePreset.c_str())) {
			for (const auto& presetName : availablePresets) {
				bool isSelected = (activePreset == presetName);
				if (ImGui::Selectable(presetName.c_str(), isSelected)) {
					if (presetName != activePreset) {
						// Switch to selected preset
						manager->SwitchToPreset(presetName);
					}
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}
		ImGui::PopItemWidth();
		
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Select a weapon type preset to load. Presets are saved in Data/SKSE/Plugins/%s/", 
				settings->presetFolder.c_str());
		}
		
		// Save As button with popup
		ImGui::SameLine();
		if (ImGui::Button("Save As...")) {
			ImGui::OpenPopup("SavePresetAs");
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Save current offsets to a new preset file");
		}
		
		// Save As popup
		static char newPresetName[128] = "";
		if (ImGui::BeginPopup("SavePresetAs")) {
			ImGui::Text("Enter new preset name:");
			ImGui::InputText("##NewPresetName", newPresetName, sizeof(newPresetName));
			
			if (ImGui::Button("Save", ImVec2(80, 0))) {
				if (strlen(newPresetName) > 0) {
					manager->SavePresetAs(newPresetName);
					manager->ClearDirty();
					newPresetName[0] = '\0';  // Clear input
					ImGui::CloseCurrentPopup();
				}
			}
			ImGui::SameLine();
			if (ImGui::Button("Cancel", ImVec2(80, 0))) {
				newPresetName[0] = '\0';
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
		
		ImGui::Spacing();
		
		bool enabled = settings->enabled;
		if (ImGui::Checkbox("Enabled", &enabled)) {
			settings->enabled = enabled;
		}
		
		// Show first-person indicator
		auto* camera = RE::PlayerCamera::GetSingleton();
		bool inFirstPerson = camera && camera->IsInFirstPerson();
		
		if (inFirstPerson) {
			ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "First Person: Active");
		} else {
			ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "First Person: Inactive");
		}
		
		// Show Stances NG status
		if (manager->IsStancesNGAvailable()) {
			Stance currentStance = manager->GetCurrentStance();
			ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "Stance: %s", GetStanceName(currentStance));
			
			// Show detection info on hover
			if (ImGui::IsItemHovered()) {
				auto detectionInfo = manager->GetStanceDetectionInfo();
				ImGui::BeginTooltip();
				ImGui::Text("Stances NG Detection:");
				ImGui::Text("  Initialized: %s", detectionInfo.initialized ? "Yes" : "No");
				ImGui::Text("  High Spell: %s", detectionInfo.highFound ? "Found" : "Not Found");
				ImGui::Text("  Mid Spell: %s", detectionInfo.midFound ? "Found" : "Not Found");
				ImGui::Text("  Low Spell: %s", detectionInfo.lowFound ? "Found" : "Not Found");
				if (!detectionInfo.highFound && !detectionInfo.midFound && !detectionInfo.lowFound) {
					ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Using fallback effect detection");
				}
				ImGui::EndTooltip();
			}
		} else if (settings->stancesNGInstalled) {
			ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Stances NG: Disabled");
		}
		
		// Show current blend factor
		float blendFactor = manager->GetCurrentBlendFactor();
		ImGui::Text("Blend Factor: %.2f", blendFactor);
		if (blendFactor < 1.0f) {
			ImGui::SameLine();
			
			std::string reason;
			if (!manager->IsWeaponDrawn()) {
				reason = "sheathed";
			}
			if (manager->IsInAction()) {
				if (!reason.empty()) reason += " + ";
				reason += "action";
			}
			if (manager->IsInAnimation()) {
				if (!reason.empty()) reason += " + ";
				reason += "animation";
			}
			
			if (!reason.empty()) {
				ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "(%s)", reason.c_str());
			}
		}
	}
	
	void DrawWeaponInfo()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		auto info = manager->GetEquippedWeaponInfo();
		
		ImGui::Text("Currently Equipped:");
		
		if (info.hasWeapon) {
			ImGui::BulletText("Name: %s", info.displayName.c_str());
			ImGui::BulletText("Type: %s", WeaponAdjustManager::GetWeaponTypeDisplayName(info.type));
			// Show custom type if detected
			if (info.IsCustomType()) {
				ImGui::BulletText("Custom Type: %s", info.customTypeName.c_str());
			}
			ImGui::BulletText("EditorID: %s", info.editorID.c_str());
			ImGui::BulletText("FormID: 0x%08X", info.formID);
			
			// Button to use current weapon
			if (ImGui::Button("Use Current Weapon")) {
				State::selectedWeaponType = info.type;
				State::currentSpecificWeaponID = info.editorID;
				State::selectedStance = manager->GetCurrentStance();
				// Also set custom type if detected
				if (info.IsCustomType()) {
					State::selectedCustomTypeName = info.customTypeName;
				} else {
					State::selectedCustomTypeName.clear();
				}
				SaveStateToSettings();
			}
			
			ImGui::SameLine();
			
			// Debug button to log weapon's keywords
			if (ImGui::Button("Log Keywords")) {
				auto* player = RE::PlayerCharacter::GetSingleton();
				if (player) {
					auto* rightEquip = player->GetEquippedObject(false);
					if (rightEquip && rightEquip->IsWeapon()) {
						auto* weapon = rightEquip->As<RE::TESObjectWEAP>();
						if (weapon) {
							logger::info("=== Keywords for '{}' (FormID: 0x{:08X}) ===", 
								weapon->GetName(), weapon->GetFormID());
							
							// Get keywords from the weapon using BGSKeywordForm interface
							auto* keywordForm = weapon->As<RE::BGSKeywordForm>();
							if (keywordForm && keywordForm->numKeywords > 0) {
								for (uint32_t i = 0; i < keywordForm->numKeywords; ++i) {
									auto* kw = keywordForm->keywords[i];
									if (kw) {
										const char* editorID = kw->GetFormEditorID();
										logger::info("  Keyword: {} (FormID: 0x{:08X})", 
											editorID ? editorID : "<no editorID>", kw->GetFormID());
									}
								}
							} else {
								logger::info("  (No keywords)");
							}
							logger::info("=== End Keywords ===");
							RE::DebugNotification("Keywords logged to FPWeaponAdjust.log");
						}
					}
				}
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Log all keywords of equipped weapon to the log file");
			}
		} else {
			ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "No weapon equipped");
		}
	}
	
	void DrawModeSelector()
	{
		ImGui::Text("Edit Mode:");
		
		int mode = static_cast<int>(State::currentEditMode);
		ImGui::RadioButton("Weapon Type", &mode, 0);
		ImGui::SameLine();
		ImGui::RadioButton("Specific Weapon", &mode, 1);
		State::currentEditMode = static_cast<State::EditMode>(mode);
		
		if (State::currentEditMode == State::EditMode::WeaponType) {
			ImGui::TextWrapped("Adjustments apply to ALL weapons of the selected type.");
		} else {
			ImGui::TextWrapped("Adjustments apply only to the specific weapon selected.");
		}
	}
	
	void DrawWeaponTypeSelector()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("Select Weapon Type:");
		
		const auto& types = WeaponAdjustManager::GetAllWeaponTypes();
		const auto customTypeNames = manager->GetCustomWeaponTypeNames();
		
		// Get current selection display name
		const char* currentDisplayName = State::IsEditingCustomType() 
			? State::selectedCustomTypeName.c_str() 
			: WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
		
		// Weapon type dropdown
		ImGui::SetNextItemWidth(-1);  // Full width
		
		if (ImGui::BeginCombo("##WeaponType", currentDisplayName)) {
			// Standard weapon types
			for (const auto& info : types) {
				bool isSelected = !State::IsEditingCustomType() && (State::selectedWeaponType == info.type);
				
				// Check if this type has offsets (check all 4 variants)
				bool hasNormalOffset = manager->HasWeaponTypeOffset(info.type, State::selectedStance, OffsetVariant::Normal);
				bool hasSneakOffset = manager->HasWeaponTypeOffset(info.type, State::selectedStance, OffsetVariant::Sneak);
				bool hasNormalJumpOffset = manager->HasWeaponTypeOffset(info.type, State::selectedStance, OffsetVariant::NormalJump);
				bool hasSneakJumpOffset = manager->HasWeaponTypeOffset(info.type, State::selectedStance, OffsetVariant::SneakJump);
				std::string displayName = info.displayName;
				// Build suffix showing which variants exist
				std::string suffix;
				if (hasNormalOffset) suffix += "*";
				if (hasSneakOffset) suffix += "S";
				if (hasNormalJumpOffset) suffix += "J";
				if (hasSneakJumpOffset) suffix += "sj";
				if (!suffix.empty()) {
					displayName += " " + suffix;
				}
				
				if (ImGui::Selectable(displayName.c_str(), isSelected)) {
					State::selectedWeaponType = info.type;
					State::selectedCustomTypeName.clear();  // Clear custom type
					// Load the offset for this type when selected (editing mode = true)
					manager->GetWeaponTypeOffset(State::selectedWeaponType, State::selectedStance, State::editingVariant, true);
					// Save state for next session
					SaveStateToSettings();
				}
				if (isSelected) {
					ImGui::SetItemDefaultFocus();
				}
			}
			
			// Custom weapon types (if any exist)
			if (!customTypeNames.empty()) {
				ImGui::Separator();
				ImGui::TextDisabled("-- Custom Types --");
				
				for (const auto& customName : customTypeNames) {
					bool isSelected = State::IsEditingCustomType() && (State::selectedCustomTypeName == customName);
					
					// Check if this custom type has offsets
					bool hasNormalOffset = manager->HasCustomWeaponTypeOffset(customName, State::selectedStance, OffsetVariant::Normal);
					bool hasSneakOffset = manager->HasCustomWeaponTypeOffset(customName, State::selectedStance, OffsetVariant::Sneak);
					bool hasNormalJumpOffset = manager->HasCustomWeaponTypeOffset(customName, State::selectedStance, OffsetVariant::NormalJump);
					bool hasSneakJumpOffset = manager->HasCustomWeaponTypeOffset(customName, State::selectedStance, OffsetVariant::SneakJump);
					
					std::string displayName = customName;
					std::string suffix;
					if (hasNormalOffset) suffix += "*";
					if (hasSneakOffset) suffix += "S";
					if (hasNormalJumpOffset) suffix += "J";
					if (hasSneakJumpOffset) suffix += "sj";
					if (!suffix.empty()) {
						displayName += " " + suffix;
					}
					
					if (ImGui::Selectable(displayName.c_str(), isSelected)) {
						State::selectedCustomTypeName = customName;
						// Load the offset for this custom type when selected (editing mode = true)
						manager->GetCustomWeaponTypeOffset(customName, State::selectedStance, State::editingVariant, true);
						// Save state for next session
						SaveStateToSettings();
					}
					if (isSelected) {
						ImGui::SetItemDefaultFocus();
					}
				}
			}
			ImGui::EndCombo();
		}
		
		// "Select Equipped" button on next line
		auto info = manager->GetEquippedWeaponInfo();
		if (info.hasWeapon) {
			if (ImGui::Button("Select Equipped")) {
				// Set to equipped weapon's type (or custom type if detected)
				if (info.IsCustomType()) {
					State::selectedCustomTypeName = info.customTypeName;
				} else {
					State::selectedWeaponType = info.type;
					State::selectedCustomTypeName.clear();
				}
				SaveStateToSettings();
			}
			if (ImGui::IsItemHovered()) {
				std::string tooltip = "Select type: ";
				if (info.IsCustomType()) {
					tooltip += info.customTypeName + " (custom)";
				} else {
					tooltip += WeaponAdjustManager::GetWeaponTypeDisplayName(info.type);
				}
				ImGui::SetTooltip("%s", tooltip.c_str());
			}
		} else {
			ImGui::BeginDisabled();
			ImGui::Button("Select Equipped");
			ImGui::EndDisabled();
			if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
				ImGui::SetTooltip("No weapon equipped");
			}
		}
	}
	
	void DrawSpecificWeaponPanel()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("Specific Weapon EditorID:");
		
		static char editorIDBuffer[256] = "";
		if (State::currentSpecificWeaponID.length() < sizeof(editorIDBuffer)) {
			strncpy_s(editorIDBuffer, State::currentSpecificWeaponID.c_str(), sizeof(editorIDBuffer) - 1);
		}
		
		if (ImGui::InputText("##EditorID", editorIDBuffer, sizeof(editorIDBuffer))) {
			State::currentSpecificWeaponID = editorIDBuffer;
		}
		
		ImGui::SameLine();
		if (ImGui::Button("Apply")) {
			State::currentSpecificWeaponID = editorIDBuffer;
			if (!manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant)) {
				// Create new entry
				manager->SetSpecificWeaponOffset(State::currentSpecificWeaponID, WeaponOffset{}, State::selectedStance, State::editingVariant);
			}
		}
		
		// Checkbox to load existing specific weapon offset
		bool hasSpecificOffset = manager->HasSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant);
		
		if (hasSpecificOffset) {
			const char* variantText = "";
			if (State::editingVariant == OffsetVariant::Sneak) variantText = " (Sneak)";
			else if (State::editingVariant == OffsetVariant::NormalJump) variantText = " (Jump)";
			else if (State::editingVariant == OffsetVariant::SneakJump) variantText = " (Sneak Jump)";
			else if (State::editingVariant == OffsetVariant::Sprint) variantText = " (Sprint)";
			ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Custom offset exists for this weapon%s", variantText);
			
			ImGui::SameLine();
			if (ImGui::SmallButton("Remove")) {
				manager->RemoveSpecificWeaponOffset(State::currentSpecificWeaponID, State::selectedStance, State::editingVariant);
			}
		} else {
			// Option to load from saved preset
			ImGui::Checkbox("Load from Preset (if exists)", &State::loadSpecificWeaponForEditing);
			if (State::loadSpecificWeaponForEditing && !State::currentSpecificWeaponID.empty()) {
				manager->LoadSpecificWeaponPreset(State::currentSpecificWeaponID);
				State::loadSpecificWeaponForEditing = false;
			}
		}
	}
	
	bool OffsetSlider(const char* label, float* value, float min, float max, float step, const char* format)
	{
		bool changed = false;
		
		ImGui::PushID(label);
		
		// Minus button
		if (ImGui::Button("-")) {
			*value -= step;
			*value = std::clamp(*value, min, max);
			changed = true;
		}
		
		ImGui::SameLine();
		
		// Slider
		ImVec2 contentRegion;
		ImGui::GetContentRegionAvail(&contentRegion);
		ImGui::SetNextItemWidth(contentRegion.x - 60);
		if (ImGui::SliderFloat("##slider", value, min, max, format)) {
			changed = true;
		}
		
		ImGui::SameLine();
		
		// Plus button
		if (ImGui::Button("+")) {
			*value += step;
			*value = std::clamp(*value, min, max);
			changed = true;
		}
		
		ImGui::SameLine();
		ImGui::Text("%s", label);
		
		ImGui::PopID();
		
		return changed;
	}
	
	void DrawOffsetEditor(WeaponOffset& offset, const char* label)
	{
		auto* settings = Settings::GetSingleton();
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("Adjustments for: %s", label);
		
		bool changed = false;
		
		// Position adjustments
		if (ImGui::TreeNodeEx("Position", ImGuiTreeNodeFlags_DefaultOpen)) {
			changed |= OffsetSlider("X (Left/Right)", &offset.posX, -50.0f, 50.0f, settings->positionStep, "%.2f");
			changed |= OffsetSlider("Y (Forward/Back)", &offset.posY, -50.0f, 50.0f, settings->positionStep, "%.2f");
			changed |= OffsetSlider("Z (Up/Down)", &offset.posZ, -50.0f, 50.0f, settings->positionStep, "%.2f");
			ImGui::TreePop();
		}
		
		// Rotation adjustments
		if (ImGui::TreeNodeEx("Rotation", ImGuiTreeNodeFlags_DefaultOpen)) {
			changed |= OffsetSlider("Pitch (X)", &offset.rotX, -90.0f, 90.0f, settings->rotationStep, "%.1f deg");
			changed |= OffsetSlider("Yaw (Y)", &offset.rotY, -90.0f, 90.0f, settings->rotationStep, "%.1f deg");
			changed |= OffsetSlider("Roll (Z)", &offset.rotZ, -90.0f, 90.0f, settings->rotationStep, "%.1f deg");
			ImGui::TreePop();
		}
		
		// Scale adjustment
		if (ImGui::TreeNodeEx("Scale", ImGuiTreeNodeFlags_DefaultOpen)) {
			changed |= OffsetSlider("Scale", &offset.scale, 0.5f, 2.0f, settings->scaleStep, "%.2fx");
			ImGui::TreePop();
		}
		
		if (changed) {
			manager->MarkDirty();
		}
		
		// Reset buttons
		ImGui::Spacing();
		if (ImGui::Button("Reset Position/Rotation")) {
			offset.Reset();
			manager->MarkDirty();
		}
		
		ImGui::SameLine();
		if (ImGui::Button("Reset All")) {
			offset.ResetAll();
			manager->MarkDirty();
		}
		
		// Show dirty indicator
		if (manager->IsDirty()) {
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "(Unsaved changes)");
		}
	}
	
	void DrawSaveLoadButtons()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::Text("Save/Load:");
		
		if (State::currentEditMode == State::EditMode::WeaponType) {
			// Save button - behavior depends on whether editing custom or standard type
			if (State::IsEditingCustomType()) {
				std::string saveThisLabel = std::string("Save ") + State::selectedCustomTypeName;
				if (ImGui::Button(saveThisLabel.c_str())) {
					// For custom types, save all weapon type presets (includes custom types)
					manager->SaveWeaponTypePresets();
					manager->ClearDirty();
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Save all weapon type offsets including %s (custom type)", 
						State::selectedCustomTypeName.c_str());
				}
			} else {
				std::string saveThisLabel = std::string("Save ") + WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
				if (ImGui::Button(saveThisLabel.c_str())) {
					manager->SaveSingleWeaponTypePreset(State::selectedWeaponType);
					manager->ClearDirty();
				}
				if (ImGui::IsItemHovered()) {
					ImGui::SetTooltip("Save only the %s offsets (all stances)", 
						WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType));
				}
			}
			
			ImGui::SameLine();
			
			if (ImGui::Button("Save All Types")) {
				manager->SaveWeaponTypePresets();
				manager->ClearDirty();
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Save all weapon type offsets to %s.json", 
					manager->GetActivePresetName().c_str());
			}
			
			ImGui::SameLine();
			
			if (ImGui::Button("Load All Types")) {
				manager->LoadWeaponTypePresets();
			}
		} else {
			if (ImGui::Button("Save This Weapon")) {
				if (!State::currentSpecificWeaponID.empty()) {
					manager->SaveSpecificWeaponPreset(State::currentSpecificWeaponID);
					manager->ClearDirty();
				}
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Save offsets for %s (all stances)", State::currentSpecificWeaponID.c_str());
			}
			
			ImGui::SameLine();
			
			if (ImGui::Button("Load This Weapon")) {
				if (!State::currentSpecificWeaponID.empty()) {
					manager->LoadSpecificWeaponPreset(State::currentSpecificWeaponID);
				}
			}
		}
		
		ImGui::SameLine();
		
		if (ImGui::Button("Reload All")) {
			manager->LoadAllPresets();
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Reload all presets from disk");
		}
	}
	
	void DrawPresetList()
	{
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		// List weapon type presets
		ImGui::Text("Weapon Type Presets:");
		
		auto availablePresets = manager->GetAvailablePresets();
		std::string activePreset = manager->GetActivePresetName();
		
		if (availablePresets.empty()) {
			ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "  (No weapon type presets saved)");
		} else {
			for (const auto& preset : availablePresets) {
				bool isActive = (preset == activePreset);
				
				if (isActive) {
					ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "  * %s.json (active)", preset.c_str());
				} else {
					ImGui::BulletText("%s.json", preset.c_str());
				}
			}
		}
		
		// List specific weapon presets
		ImGui::Spacing();
		ImGui::Text("Specific Weapon Presets:");
		
		auto presets = manager->GetSavedSpecificWeaponPresets();
		if (presets.empty()) {
			ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "  (No specific weapon presets saved)");
		} else {
			for (const auto& preset : presets) {
				ImGui::PushID(preset.c_str());
				
				if (ImGui::Selectable(preset.c_str(), State::currentSpecificWeaponID == preset)) {
					State::currentSpecificWeaponID = preset;
					State::currentEditMode = State::EditMode::SpecificWeapon;
					manager->LoadSpecificWeaponPreset(preset);
				}
				
				ImGui::PopID();
			}
		}
		
		// Show preset folder path
		ImGui::Spacing();
		ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Preset folder: %s", 
			manager->GetPresetFolderPath().string().c_str());
	}
	
	void __stdcall RenderOverlay()
	{
		auto* settings = Settings::GetSingleton();
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		// Check if either overlay should be visible
		bool showEvents = settings->showAnimEventOverlay;
		bool showTiming = settings->showAnimTimingOverlay;
		
		if (!showEvents && !showTiming) {
			if (overlayWindow) {
				overlayWindow->IsOpen.store(false);
			}
			return;
		}
		
		// Ensure window is open
		if (overlayWindow) {
			overlayWindow->IsOpen.store(true);
		}
		
		// Position in top-right corner
		ImGuiIO* io = ImGui::GetIO();
		ImVec2 windowPos = ImVec2(io->DisplaySize.x - 320.0f, 10.0f);
		ImGui::SetNextWindowPos(windowPos, ImGuiCond_Always, ImVec2(0.0f, 0.0f));
		ImGui::SetNextWindowSize(ImVec2(310.0f, 0.0f), ImGuiCond_Always);
		
		// Semi-transparent background
		ImGui::SetNextWindowBgAlpha(0.7f);
		
		ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
		                         ImGuiWindowFlags_NoResize |
		                         ImGuiWindowFlags_NoMove |
		                         ImGuiWindowFlags_NoScrollbar |
		                         ImGuiWindowFlags_NoSavedSettings |
		                         ImGuiWindowFlags_NoFocusOnAppearing |
		                         ImGuiWindowFlags_NoNav |
		                         ImGuiWindowFlags_NoInputs;
		
		if (ImGui::Begin("##AnimEventOverlay", nullptr, flags)) {
			// Animation Timing section (shown first if enabled)
			if (showTiming) {
				ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.8f, 1.0f), "Animation Timing");
				ImGui::Separator();
				
				const auto& timing = manager->GetCurrentAnimTiming();
				
				if (timing.active) {
					// Show current action
					ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "Action: %s", timing.eventName.c_str());
					
					// Show elapsed time
					ImGui::Text("Elapsed: %.2fs", timing.graphElapsed);
					
					// Show duration if available
					if (timing.graphDuration > 0.0f) {
						// Calculate percentage
						float progress = std::min(1.0f, timing.graphElapsed / timing.graphDuration);
						
						ImGui::Text("Duration: %.2fs (%.0f%%)", timing.graphDuration, progress * 100.0f);
						
						// Visual progress bar
						ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), "");
					} else {
						ImGui::TextColored(ImVec4(0.6f, 0.6f, 0.6f, 1.0f), "Duration: (not available)");
					}
				} else {
					ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Action: Idle");
					ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "(no active animation)");
				}
				
				if (showEvents) {
					ImGui::Spacing();
				}
			}
			
			// Animation Events section (shown if enabled)
			if (showEvents) {
				ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.2f, 1.0f), "Animation Events");
				ImGui::Separator();
			
			const auto& recentEvents = manager->GetRecentEvents();
			float currentTime = manager->GetCurrentGameTime();
			
			if (recentEvents.empty()) {
				ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "(waiting for events...)");
			} else {
				for (const auto& evt : recentEvents) {
					float age = currentTime - evt.timestamp;
					
					// Fade out old events
					float alpha = 1.0f;
					if (age > 2.0f) {
						alpha = std::max(0.3f, 1.0f - (age - 2.0f) * 0.2f);
					}
					
					// Color based on event type
					ImVec4 color(0.8f, 0.8f, 0.8f, alpha);
					
					// Highlight important events
					if (evt.name.find("attack") != std::string::npos || 
					    evt.name.find("Attack") != std::string::npos ||
					    evt.name.find("Swing") != std::string::npos) {
						color = ImVec4(1.0f, 0.4f, 0.4f, alpha);  // Red for attacks
					} else if (evt.name.find("block") != std::string::npos || 
					           evt.name.find("Block") != std::string::npos) {
						color = ImVec4(0.4f, 0.6f, 1.0f, alpha);  // Blue for block
					} else if (evt.name.find("bow") != std::string::npos || 
					           evt.name.find("Bow") != std::string::npos ||
					           evt.name.find("arrow") != std::string::npos) {
						color = ImVec4(0.4f, 1.0f, 0.4f, alpha);  // Green for bow
					} else if (evt.name.find("Cast") != std::string::npos ||
					           evt.name.find("Spell") != std::string::npos) {
						color = ImVec4(0.8f, 0.4f, 1.0f, alpha);  // Purple for magic
					} else if (evt.name.find("weapon") != std::string::npos ||
					           evt.name.find("Weapon") != std::string::npos ||
					           evt.name.find("Equip") != std::string::npos ||
					           evt.name.find("equip") != std::string::npos) {
						color = ImVec4(1.0f, 0.8f, 0.2f, alpha);  // Yellow for equip
					} else if (evt.name.find("Sprint") != std::string::npos ||
					           evt.name.find("sprint") != std::string::npos) {
						color = ImVec4(0.2f, 1.0f, 0.8f, alpha);  // Cyan for sprint
					} else if (evt.name.find("recoil") != std::string::npos ||
					           evt.name.find("Recoil") != std::string::npos ||
					           evt.name.find("Collision_Recoil") != std::string::npos) {
						color = ImVec4(1.0f, 0.6f, 0.2f, alpha);  // Orange for recoil (Precision)
					}
					
					ImGui::TextColored(color, "[%.1fs] %s", age, evt.name.c_str());
				}
			}
			} // End if (showEvents)
			
			// Show blend states at bottom (always shown)
			ImGui::Separator();
			float equipBlend = manager->GetCurrentEquipBlendFactor();
			float actionBlend = manager->GetCurrentActionBlendFactor();
			float combined = manager->GetCurrentBlendFactor();
			
			ImGui::Text("Equip: %.0f%%  Action: %.0f%%  Total: %.0f%%", 
				equipBlend * 100.0f, actionBlend * 100.0f, combined * 100.0f);
		}
		ImGui::End();
	}
	
	// Helper to get variant name
	const char* GetVariantName(OffsetVariant variant)
	{
		switch (variant) {
		case OffsetVariant::Normal: return "Normal";
		case OffsetVariant::Sneak: return "Sneak";
		case OffsetVariant::NormalJump: return "Normal Jump";
		case OffsetVariant::SneakJump: return "Sneak Jump";
		case OffsetVariant::Sprint: return "Sprint";
		default: return "Unknown";
		}
	}
	
	void DrawCopyButtons()
	{
		ImGui::Spacing();
		
		// Copy Variant button
		if (ImGui::Button("Copy Variant To...")) {
			State::showCopyVariantDialog = true;
			State::copySourceVariant = State::editingVariant;
			State::copyTargetVariant = OffsetVariant::Normal;
			State::copyConfirmationPending = false;
		}
		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("Copy all values from current variant (%s) to another variant", 
				GetVariantName(State::editingVariant));
		}
		
		ImGui::SameLine();
		
		// Copy Weapon Type button
		if (ImGui::Button("Copy Type To...")) {
			State::showCopyWeaponTypeDialog = true;
			State::copySourceWeaponType = State::selectedWeaponType;
			State::copySourceCustomType = State::selectedCustomTypeName;
			State::copyTargetWeaponType = RE::WEAPON_TYPE::kHandToHandMelee;
			State::copyTargetCustomType.clear();
			State::copyConfirmationPending = false;
		}
		if (ImGui::IsItemHovered()) {
			std::string sourceName = State::IsEditingCustomType() 
				? State::selectedCustomTypeName 
				: WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
			ImGui::SetTooltip("Copy ALL offsets from %s to another weapon type\n(includes all stances and variants)", 
				sourceName.c_str());
		}
	}
	
	void DrawCopyVariantDialog()
	{
		if (!State::showCopyVariantDialog) {
			return;
		}
		
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::OpenPopup("Copy Variant##CopyVariantPopup");
		
		ImGuiIO* io = ImGui::GetIO();
		ImVec2 center;
		center.x = io->DisplaySize.x * 0.5f;
		center.y = io->DisplaySize.y * 0.5f;
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		
		if (ImGui::BeginPopupModal("Copy Variant##CopyVariantPopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			std::string typeName = State::IsEditingCustomType() 
				? State::selectedCustomTypeName 
				: WeaponAdjustManager::GetWeaponTypeDisplayName(State::selectedWeaponType);
			
			ImGui::Text("Copy variant values for: %s (%s)", typeName.c_str(), GetStanceName(State::selectedStance));
			ImGui::Separator();
			
			ImGui::Text("Source Variant:");
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "%s", GetVariantName(State::copySourceVariant));
			
			ImGui::Spacing();
			ImGui::Text("Copy To Variant:");
			
			// Target variant selector
			const char* variantNames[] = { "Normal", "Sneak", "Normal Jump", "Sneak Jump", "Sprint" };
			int targetIndex = static_cast<int>(State::copyTargetVariant);
			if (ImGui::Combo("##TargetVariant", &targetIndex, variantNames, 5)) {
				State::copyTargetVariant = static_cast<OffsetVariant>(targetIndex);
				State::copyConfirmationPending = false;
			}
			
			// Warning if same variant
			if (State::copySourceVariant == State::copyTargetVariant) {
				ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Source and target are the same!");
			}
			
			ImGui::Separator();
			
			// Confirmation step
			if (!State::copyConfirmationPending) {
				if (ImGui::Button("Preview Copy", ImVec2(120, 0))) {
					if (State::copySourceVariant != State::copyTargetVariant) {
						State::copyConfirmationPending = true;
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Cancel", ImVec2(80, 0))) {
					State::showCopyVariantDialog = false;
					ImGui::CloseCurrentPopup();
				}
			} else {
				// Show what will be copied
				ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "This will copy:");
				ImGui::BulletText("Position offsets (X, Y, Z)");
				ImGui::BulletText("Rotation offsets (X, Y, Z)");
				ImGui::BulletText("Scale value");
				ImGui::BulletText("All blend settings");
				
				ImGui::Spacing();
				ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Target variant will be overwritten!");
				
				ImGui::Spacing();
				if (ImGui::Button("Confirm Copy", ImVec2(120, 0))) {
					// Perform the copy
					WeaponOffset* sourceOffset = nullptr;
					if (State::IsEditingCustomType()) {
						sourceOffset = &manager->GetCustomWeaponTypeOffset(State::selectedCustomTypeName, State::selectedStance, State::copySourceVariant);
					} else {
						sourceOffset = &manager->GetWeaponTypeOffset(State::selectedWeaponType, State::selectedStance, State::copySourceVariant);
					}
					
					WeaponOffset copiedOffset = *sourceOffset;  // Copy the offset
					
					if (State::IsEditingCustomType()) {
						manager->SetCustomWeaponTypeOffset(State::selectedCustomTypeName, copiedOffset, State::selectedStance, State::copyTargetVariant);
					} else {
						manager->SetWeaponTypeOffset(State::selectedWeaponType, copiedOffset, State::selectedStance, State::copyTargetVariant);
					}
					
					manager->MarkDirty();
					State::showCopyVariantDialog = false;
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button("Back", ImVec2(80, 0))) {
					State::copyConfirmationPending = false;
				}
				ImGui::SameLine();
				if (ImGui::Button("Cancel", ImVec2(80, 0))) {
					State::showCopyVariantDialog = false;
					ImGui::CloseCurrentPopup();
				}
			}
			
			ImGui::EndPopup();
		}
	}
	
	void DrawCopyWeaponTypeDialog()
	{
		if (!State::showCopyWeaponTypeDialog) {
			return;
		}
		
		auto* manager = WeaponAdjustManager::GetSingleton();
		
		ImGui::OpenPopup("Copy Weapon Type##CopyWeaponTypePopup");
		
		ImGuiIO* io = ImGui::GetIO();
		ImVec2 center;
		center.x = io->DisplaySize.x * 0.5f;
		center.y = io->DisplaySize.y * 0.5f;
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
		
		if (ImGui::BeginPopupModal("Copy Weapon Type##CopyWeaponTypePopup", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
			// Source display
			std::string sourceName = State::copySourceCustomType.empty() 
				? WeaponAdjustManager::GetWeaponTypeDisplayName(State::copySourceWeaponType) 
				: State::copySourceCustomType;
			
			ImGui::Text("Copy ALL offsets from weapon type:");
			ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "  %s", sourceName.c_str());
			ImGui::Separator();
			
			ImGui::Text("Copy To Weapon Type:");
			
			const auto& types = WeaponAdjustManager::GetAllWeaponTypes();
			const auto customTypeNames = manager->GetCustomWeaponTypeNames();
			
			// Get current target display name
			std::string targetDisplayName = State::copyTargetCustomType.empty()
				? WeaponAdjustManager::GetWeaponTypeDisplayName(State::copyTargetWeaponType)
				: State::copyTargetCustomType;
			
			if (ImGui::BeginCombo("##TargetWeaponType", targetDisplayName.c_str())) {
				// Standard weapon types
				for (const auto& info : types) {
					bool isSelected = State::copyTargetCustomType.empty() && State::copyTargetWeaponType == info.type;
					if (ImGui::Selectable(info.displayName, isSelected)) {
						State::copyTargetWeaponType = info.type;
						State::copyTargetCustomType.clear();
						State::copyConfirmationPending = false;
					}
				}
				
				// Custom types
				if (!customTypeNames.empty()) {
					ImGui::Separator();
					ImGui::TextDisabled("Custom Types:");
					for (const auto& customName : customTypeNames) {
						bool isSelected = State::copyTargetCustomType == customName;
						if (ImGui::Selectable(customName.c_str(), isSelected)) {
							State::copyTargetCustomType = customName;
							State::copyConfirmationPending = false;
						}
					}
				}
				
				ImGui::EndCombo();
			}
			
			// Warning if same type
			bool sameType = (State::copySourceCustomType.empty() && State::copyTargetCustomType.empty() && 
				State::copySourceWeaponType == State::copyTargetWeaponType) ||
				(!State::copySourceCustomType.empty() && State::copySourceCustomType == State::copyTargetCustomType);
			
			if (sameType) {
				ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Source and target are the same!");
			}
			
			ImGui::Separator();
			
			// Confirmation step
			if (!State::copyConfirmationPending) {
				if (ImGui::Button("Preview Copy", ImVec2(120, 0))) {
					if (!sameType) {
						State::copyConfirmationPending = true;
					}
				}
				ImGui::SameLine();
				if (ImGui::Button("Cancel", ImVec2(80, 0))) {
					State::showCopyWeaponTypeDialog = false;
					ImGui::CloseCurrentPopup();
				}
			} else {
				// Show detailed warning about what will be copied
				ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.4f, 1.0f), "This will copy ALL of the following:");
				
				ImGui::Spacing();
				ImGui::TextColored(ImVec4(0.8f, 0.8f, 1.0f, 1.0f), "For EACH stance (Neutral, Left, Right, etc.):");
				ImGui::BulletText("Normal variant offsets + blend settings");
				ImGui::BulletText("Sneak variant offsets + blend settings");
				ImGui::BulletText("Normal Jump variant offsets + blend settings");
				ImGui::BulletText("Sneak Jump variant offsets + blend settings");
				ImGui::BulletText("Sprint variant offsets + blend settings");
				
				ImGui::Spacing();
				ImGui::TextColored(ImVec4(0.8f, 1.0f, 0.8f, 1.0f), "Each offset includes:");
				ImGui::BulletText("Position (X, Y, Z)");
				ImGui::BulletText("Rotation (X, Y, Z)");
				ImGui::BulletText("Scale");
				ImGui::BulletText("Action blend toggles");
				ImGui::BulletText("All blend speed/curve settings");
				
				ImGui::Spacing();
				ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "WARNING: All existing offsets for the target type will be overwritten!");
				
				ImGui::Spacing();
				if (ImGui::Button("Confirm Copy", ImVec2(120, 0))) {
					// Perform the full copy - all stances and variants
					for (int stanceIdx = 0; stanceIdx < static_cast<int>(Stance::COUNT); ++stanceIdx) {
						Stance stance = static_cast<Stance>(stanceIdx);
						
						for (int variantIdx = 0; variantIdx < 5; ++variantIdx) {
							OffsetVariant variant = static_cast<OffsetVariant>(variantIdx);
							
							// Get source offset
							WeaponOffset* sourceOffset = nullptr;
							if (!State::copySourceCustomType.empty()) {
								sourceOffset = &manager->GetCustomWeaponTypeOffset(State::copySourceCustomType, stance, variant);
							} else {
								sourceOffset = &manager->GetWeaponTypeOffset(State::copySourceWeaponType, stance, variant);
							}
							
							WeaponOffset copiedOffset = *sourceOffset;
							
							// Set target offset
							if (!State::copyTargetCustomType.empty()) {
								manager->SetCustomWeaponTypeOffset(State::copyTargetCustomType, copiedOffset, stance, variant);
							} else {
								manager->SetWeaponTypeOffset(State::copyTargetWeaponType, copiedOffset, stance, variant);
							}
						}
					}
					
					manager->MarkDirty();
					State::showCopyWeaponTypeDialog = false;
					ImGui::CloseCurrentPopup();
				}
				ImGui::SameLine();
				if (ImGui::Button("Back", ImVec2(80, 0))) {
					State::copyConfirmationPending = false;
				}
				ImGui::SameLine();
				if (ImGui::Button("Cancel", ImVec2(80, 0))) {
					State::showCopyWeaponTypeDialog = false;
					ImGui::CloseCurrentPopup();
				}
			}
			
			ImGui::EndPopup();
		}
	}
}

