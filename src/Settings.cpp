#include "Settings.h"

void to_json(json& j, const ActionBlendConfig& c)
{
	j = json{
		{"blendInSpeed", c.blendInSpeed},
		{"blendOutSpeed", c.blendOutSpeed},
		{"blendInType", static_cast<int>(c.blendInType)},
		{"blendOutType", static_cast<int>(c.blendOutType)},
		{"minIntensity", c.minIntensity},
		{"blendBackTrigger", static_cast<int>(c.blendBackTrigger)},
		{"blendBackEventDelay", c.blendBackEventDelay}
	};
}

void from_json(const json& j, ActionBlendConfig& c)
{
	if (j.contains("blendInSpeed")) j.at("blendInSpeed").get_to(c.blendInSpeed);
	if (j.contains("blendOutSpeed")) j.at("blendOutSpeed").get_to(c.blendOutSpeed);
	if (j.contains("blendInType")) c.blendInType = static_cast<BlendType>(j.at("blendInType").get<int>());
	if (j.contains("blendOutType")) c.blendOutType = static_cast<BlendType>(j.at("blendOutType").get<int>());
	if (j.contains("minIntensity")) j.at("minIntensity").get_to(c.minIntensity);
	if (j.contains("blendBackTrigger")) c.blendBackTrigger = static_cast<BlendBackTrigger>(j.at("blendBackTrigger").get<int>());
	if (j.contains("blendBackEventDelay")) j.at("blendBackEventDelay").get_to(c.blendBackEventDelay);
}

void to_json(json& j, const BlendSettings& b)
{
	j = json{
		{"attack", b.attack},
		{"powerAttack", b.powerAttack},
		{"block", b.block},
		{"shieldBash", b.shieldBash},
		{"bow", b.bow},
		{"magic", b.magic},
		{"sprint", b.sprint},
		{"recoil", b.recoil},
		{"animationBlendInSpeed", b.animationBlendInSpeed},
		{"animationBlendOutSpeed", b.animationBlendOutSpeed},
		{"animationBlendType", static_cast<int>(b.animationBlendType)},
		{"animationMinIntensity", b.animationMinIntensity},
		{"equipBlendSpeed", b.equipBlendSpeed},
		{"equipBlendType", static_cast<int>(b.equipBlendType)},
		{"equipTrigger", static_cast<int>(b.equipTrigger)},
		{"holsterBlendSpeed", b.holsterBlendSpeed},
		{"holsterBlendType", static_cast<int>(b.holsterBlendType)},
		{"holsterTrigger", static_cast<int>(b.holsterTrigger)},
		{"sneakBlendSpeed", b.sneakBlendSpeed},
		{"sneakBlendType", static_cast<int>(b.sneakBlendType)},
		{"jumpBlendSpeed", b.jumpBlendSpeed},
		{"jumpBlendType", static_cast<int>(b.jumpBlendType)},
		{"sprintBlendSpeed", b.sprintBlendSpeed},
		{"sprintBlendType", static_cast<int>(b.sprintBlendType)},
		{"sprintBlendInSpeed", b.sprintBlendInSpeed},
		{"sprintBlendOutSpeed", b.sprintBlendOutSpeed},
		{"sprintBlendInType", static_cast<int>(b.sprintBlendInType)},
		{"sprintBlendOutType", static_cast<int>(b.sprintBlendOutType)},
		{"gpmaBlendInSpeed", b.gpmaBlendInSpeed},
		{"gpmaBlendOutSpeed", b.gpmaBlendOutSpeed},
		{"gpmaBlendType", static_cast<int>(b.gpmaBlendType)},
		{"paraglideBlendInSpeed", b.paraglideBlendInSpeed},
		{"paraglideBlendOutSpeed", b.paraglideBlendOutSpeed},
		{"paraglideBlendType", static_cast<int>(b.paraglideBlendType)},
		{"weaponInspectBlendInSpeed", b.weaponInspectBlendInSpeed},
		{"weaponInspectBlendOutSpeed", b.weaponInspectBlendOutSpeed},
		{"weaponInspectBlendType", static_cast<int>(b.weaponInspectBlendType)},
		{"stanceBlendSpeed", b.stanceBlendSpeed},
		{"stanceBlendType", static_cast<int>(b.stanceBlendType)},
		// Per-weapon action blend toggles
		{"blendDuringAttack", b.blendDuringAttack},
		{"blendDuringBowDraw", b.blendDuringBowDraw},
		{"blendDuringSpellCast", b.blendDuringSpellCast},
		{"blendDuringBlock", b.blendDuringBlock},
		{"blendDuringSprint", b.blendDuringSprint},
		{"blendDuringAnimation", b.blendDuringAnimation}
	};
}

// Check if a BlendSettings JSON is missing any new fields that were added in recent updates
// Returns true if the JSON should be re-saved to include new default values
bool BlendSettingsNeedsMigration(const json& j)
{
	// Check for new fields added in recent updates
	// Sprint blend settings
	if (!j.contains("sprintBlendSpeed") || !j.contains("sprintBlendType")) return true;
	if (!j.contains("sprintBlendInSpeed") || !j.contains("sprintBlendOutSpeed")) return true;
	if (!j.contains("sprintBlendInType") || !j.contains("sprintBlendOutType")) return true;
	
	// GPMA blend settings
	if (!j.contains("gpmaBlendInSpeed") || !j.contains("gpmaBlendOutSpeed") || !j.contains("gpmaBlendType")) return true;
	
	// Paraglider blend settings
	if (!j.contains("paraglideBlendInSpeed") || !j.contains("paraglideBlendOutSpeed") || !j.contains("paraglideBlendType")) return true;
	
	// Weapon inspect blend settings
	if (!j.contains("weaponInspectBlendInSpeed") || !j.contains("weaponInspectBlendOutSpeed") || !j.contains("weaponInspectBlendType")) return true;
	
	// Per-weapon action blend toggles
	if (!j.contains("blendDuringAttack") || !j.contains("blendDuringBowDraw") || 
	    !j.contains("blendDuringSpellCast") || !j.contains("blendDuringBlock") ||
	    !j.contains("blendDuringSprint") || !j.contains("blendDuringAnimation")) return true;
	
	// Recoil action config
	if (!j.contains("recoil")) return true;
	
	// Equip/holster triggers
	if (!j.contains("equipTrigger") || !j.contains("holsterTrigger")) return true;
	
	// Stance blend settings
	if (!j.contains("stanceBlendSpeed") || !j.contains("stanceBlendType")) return true;
	
	return false;
}

// Check if a WeaponOffset JSON is missing new fields
bool WeaponOffsetNeedsMigration(const json& j)
{
	if (!j.contains("blend")) return true;
	return BlendSettingsNeedsMigration(j.at("blend"));
}

void from_json(const json& j, BlendSettings& b)
{
	// Per-action settings
	if (j.contains("attack")) j.at("attack").get_to(b.attack);
	if (j.contains("powerAttack")) j.at("powerAttack").get_to(b.powerAttack);
	if (j.contains("block")) j.at("block").get_to(b.block);
	if (j.contains("shieldBash")) j.at("shieldBash").get_to(b.shieldBash);
	if (j.contains("bow")) j.at("bow").get_to(b.bow);
	if (j.contains("magic")) j.at("magic").get_to(b.magic);
	if (j.contains("sprint")) j.at("sprint").get_to(b.sprint);
	if (j.contains("recoil")) j.at("recoil").get_to(b.recoil);
	
	// Legacy support - migrate old format to attack settings
	if (j.contains("blendInSpeed")) j.at("blendInSpeed").get_to(b.attack.blendInSpeed);
	if (j.contains("blendOutSpeed")) j.at("blendOutSpeed").get_to(b.attack.blendOutSpeed);
	if (j.contains("blendInType")) b.attack.blendInType = static_cast<BlendType>(j.at("blendInType").get<int>());
	if (j.contains("blendOutType")) b.attack.blendOutType = static_cast<BlendType>(j.at("blendOutType").get<int>());
	if (j.contains("actionMinIntensity")) j.at("actionMinIntensity").get_to(b.attack.minIntensity);
	if (j.contains("blendBackTrigger")) b.attack.blendBackTrigger = static_cast<BlendBackTrigger>(j.at("blendBackTrigger").get<int>());
	if (j.contains("blendBackEventDelay")) j.at("blendBackEventDelay").get_to(b.attack.blendBackEventDelay);
	if (j.contains("useAttackWinEndForBlendBack")) {
		bool useWinEnd = j.at("useAttackWinEndForBlendBack").get<bool>();
		b.attack.blendBackTrigger = useWinEnd ? BlendBackTrigger::AttackWinEnd : BlendBackTrigger::None;
	}
	if (j.contains("blendBackAfterWinEnd")) j.at("blendBackAfterWinEnd").get_to(b.attack.blendBackEventDelay);
	
	// Animation settings
	if (j.contains("animationBlendInSpeed")) j.at("animationBlendInSpeed").get_to(b.animationBlendInSpeed);
	if (j.contains("animationBlendOutSpeed")) j.at("animationBlendOutSpeed").get_to(b.animationBlendOutSpeed);
	if (j.contains("animationBlendType")) b.animationBlendType = static_cast<BlendType>(j.at("animationBlendType").get<int>());
	if (j.contains("animationMinIntensity")) j.at("animationMinIntensity").get_to(b.animationMinIntensity);
	
	// Equip/holster settings
	if (j.contains("equipBlendSpeed")) j.at("equipBlendSpeed").get_to(b.equipBlendSpeed);
	if (j.contains("equipBlendType")) b.equipBlendType = static_cast<BlendType>(j.at("equipBlendType").get<int>());
	if (j.contains("equipTrigger")) b.equipTrigger = static_cast<EquipTrigger>(j.at("equipTrigger").get<int>());
	if (j.contains("holsterBlendSpeed")) j.at("holsterBlendSpeed").get_to(b.holsterBlendSpeed);
	if (j.contains("holsterBlendType")) b.holsterBlendType = static_cast<BlendType>(j.at("holsterBlendType").get<int>());
	if (j.contains("holsterTrigger")) b.holsterTrigger = static_cast<HolsterTrigger>(j.at("holsterTrigger").get<int>());
	
	// Sneak settings
	if (j.contains("sneakBlendSpeed")) j.at("sneakBlendSpeed").get_to(b.sneakBlendSpeed);
	if (j.contains("sneakBlendType")) b.sneakBlendType = static_cast<BlendType>(j.at("sneakBlendType").get<int>());
	
	// Jump settings
	if (j.contains("jumpBlendSpeed")) j.at("jumpBlendSpeed").get_to(b.jumpBlendSpeed);
	if (j.contains("jumpBlendType")) b.jumpBlendType = static_cast<BlendType>(j.at("jumpBlendType").get<int>());
	
	// Sprint settings
	if (j.contains("sprintBlendSpeed")) j.at("sprintBlendSpeed").get_to(b.sprintBlendSpeed);
	if (j.contains("sprintBlendType")) b.sprintBlendType = static_cast<BlendType>(j.at("sprintBlendType").get<int>());
	
	// Sprint offset blend in/out settings
	if (j.contains("sprintBlendInSpeed")) {
		j.at("sprintBlendInSpeed").get_to(b.sprintBlendInSpeed);
	} else if (j.contains("sprintBlendSpeed")) {
		// Migrate from legacy single speed
		b.sprintBlendInSpeed = b.sprintBlendSpeed;
	}
	if (j.contains("sprintBlendOutSpeed")) {
		j.at("sprintBlendOutSpeed").get_to(b.sprintBlendOutSpeed);
	} else if (j.contains("sprintBlendSpeed")) {
		// Migrate from legacy single speed
		b.sprintBlendOutSpeed = b.sprintBlendSpeed;
	}
	if (j.contains("sprintBlendInType")) {
		b.sprintBlendInType = static_cast<BlendType>(j.at("sprintBlendInType").get<int>());
	} else if (j.contains("sprintBlendType")) {
		// Migrate from legacy single type
		b.sprintBlendInType = b.sprintBlendType;
	}
	if (j.contains("sprintBlendOutType")) {
		b.sprintBlendOutType = static_cast<BlendType>(j.at("sprintBlendOutType").get<int>());
	} else if (j.contains("sprintBlendType")) {
		// Migrate from legacy single type
		b.sprintBlendOutType = b.sprintBlendType;
	}
	
	// GPMA settings
	if (j.contains("gpmaBlendInSpeed")) j.at("gpmaBlendInSpeed").get_to(b.gpmaBlendInSpeed);
	if (j.contains("gpmaBlendOutSpeed")) j.at("gpmaBlendOutSpeed").get_to(b.gpmaBlendOutSpeed);
	if (j.contains("gpmaBlendType")) b.gpmaBlendType = static_cast<BlendType>(j.at("gpmaBlendType").get<int>());
	
	// Paraglider settings
	if (j.contains("paraglideBlendInSpeed")) j.at("paraglideBlendInSpeed").get_to(b.paraglideBlendInSpeed);
	if (j.contains("paraglideBlendOutSpeed")) j.at("paraglideBlendOutSpeed").get_to(b.paraglideBlendOutSpeed);
	if (j.contains("paraglideBlendType")) b.paraglideBlendType = static_cast<BlendType>(j.at("paraglideBlendType").get<int>());
	
	// Weapon inspect settings
	if (j.contains("weaponInspectBlendInSpeed")) j.at("weaponInspectBlendInSpeed").get_to(b.weaponInspectBlendInSpeed);
	if (j.contains("weaponInspectBlendOutSpeed")) j.at("weaponInspectBlendOutSpeed").get_to(b.weaponInspectBlendOutSpeed);
	if (j.contains("weaponInspectBlendType")) b.weaponInspectBlendType = static_cast<BlendType>(j.at("weaponInspectBlendType").get<int>());
	
	// Stance settings
	if (j.contains("stanceBlendSpeed")) j.at("stanceBlendSpeed").get_to(b.stanceBlendSpeed);
	if (j.contains("stanceBlendType")) b.stanceBlendType = static_cast<BlendType>(j.at("stanceBlendType").get<int>());
	
	// Per-weapon action blend toggles
	if (j.contains("blendDuringAttack")) j.at("blendDuringAttack").get_to(b.blendDuringAttack);
	if (j.contains("blendDuringBowDraw")) j.at("blendDuringBowDraw").get_to(b.blendDuringBowDraw);
	if (j.contains("blendDuringSpellCast")) j.at("blendDuringSpellCast").get_to(b.blendDuringSpellCast);
	if (j.contains("blendDuringBlock")) j.at("blendDuringBlock").get_to(b.blendDuringBlock);
	if (j.contains("blendDuringSprint")) j.at("blendDuringSprint").get_to(b.blendDuringSprint);
	if (j.contains("blendDuringAnimation")) j.at("blendDuringAnimation").get_to(b.blendDuringAnimation);
}

void to_json(json& j, const WeaponOffset& o)
{
	j = json{
		{"posX", o.posX},
		{"posY", o.posY},
		{"posZ", o.posZ},
		{"rotX", o.rotX},
		{"rotY", o.rotY},
		{"rotZ", o.rotZ},
		{"scale", o.scale},
		{"blend", o.blend}
	};
}

void from_json(const json& j, WeaponOffset& o)
{
	if (j.contains("posX")) j.at("posX").get_to(o.posX);
	if (j.contains("posY")) j.at("posY").get_to(o.posY);
	if (j.contains("posZ")) j.at("posZ").get_to(o.posZ);
	if (j.contains("rotX")) j.at("rotX").get_to(o.rotX);
	if (j.contains("rotY")) j.at("rotY").get_to(o.rotY);
	if (j.contains("rotZ")) j.at("rotZ").get_to(o.rotZ);
	if (j.contains("scale")) j.at("scale").get_to(o.scale);
	if (j.contains("blend")) j.at("blend").get_to(o.blend);
}

void Settings::Load()
{
	constexpr auto path = L"Data/SKSE/Plugins/FPWeaponAdjust.ini";

	CSimpleIniA ini;
	ini.SetUnicode();
	
	if (ini.LoadFile(path) != SI_OK) {
		logger::warn("Could not load INI file, using defaults");
		return;
	}

	// General settings
	enabled = ini.GetBoolValue("General", "bEnabled", true);
	debugLogging = ini.GetBoolValue("General", "bDebugLogging", false);
	requireWeaponDrawn = ini.GetBoolValue("General", "bRequireWeaponDrawn", true);
	showAnimEventOverlay = ini.GetBoolValue("General", "bShowAnimEventOverlay", false);
	showAnimTimingOverlay = ini.GetBoolValue("General", "bShowAnimTimingOverlay", false);
	
	// Action blending toggles
	blendDuringAttack = ini.GetBoolValue("ActionBlend", "bBlendDuringAttack", true);
	blendDuringBowDraw = ini.GetBoolValue("ActionBlend", "bBlendDuringBowDraw", true);
	blendDuringSpellCast = ini.GetBoolValue("ActionBlend", "bBlendDuringSpellCast", true);
	blendDuringBlock = ini.GetBoolValue("ActionBlend", "bBlendDuringBlock", true);
	blendDuringAnimation = ini.GetBoolValue("ActionBlend", "bBlendDuringAnimation", true);
	blendDuringSprint = ini.GetBoolValue("ActionBlend", "bBlendDuringSprint", true);
	
	// Default blend settings - Attack (legacy INI format maps to attack)
	defaultBlend.attack.blendInSpeed = static_cast<float>(ini.GetDoubleValue("ActionBlend", "fBlendInSpeed", 5.0));
	defaultBlend.attack.blendInType = static_cast<BlendType>(ini.GetLongValue("ActionBlend", "iBlendInType", 1));
	defaultBlend.attack.blendOutSpeed = static_cast<float>(ini.GetDoubleValue("ActionBlend", "fBlendOutSpeed", 3.0));
	defaultBlend.attack.blendOutType = static_cast<BlendType>(ini.GetLongValue("ActionBlend", "iBlendOutType", 1));
	defaultBlend.attack.minIntensity = static_cast<float>(ini.GetDoubleValue("ActionBlend", "fActionMinIntensity", 0.0));
	
	// Animation blend settings
	defaultBlend.animationBlendInSpeed = static_cast<float>(ini.GetDoubleValue("AnimationBlend", "fAnimationBlendInSpeed", 8.0));
	defaultBlend.animationBlendOutSpeed = static_cast<float>(ini.GetDoubleValue("AnimationBlend", "fAnimationBlendOutSpeed", 6.0));
	defaultBlend.animationBlendType = static_cast<BlendType>(ini.GetLongValue("AnimationBlend", "iAnimationBlendType", 0));
	defaultBlend.animationMinIntensity = static_cast<float>(ini.GetDoubleValue("AnimationBlend", "fAnimationMinIntensity", 0.0));
	
	// Equip/holster blend settings - these should match draw/sheath animation length
	defaultBlend.equipBlendSpeed = static_cast<float>(ini.GetDoubleValue("EquipBlend", "fEquipBlendSpeed", 2.0));
	defaultBlend.equipBlendType = static_cast<BlendType>(ini.GetLongValue("EquipBlend", "iEquipBlendType", 1));
	defaultBlend.equipTrigger = static_cast<EquipTrigger>(ini.GetLongValue("EquipBlend", "iEquipTrigger", 0));
	defaultBlend.holsterBlendSpeed = static_cast<float>(ini.GetDoubleValue("EquipBlend", "fHolsterBlendSpeed", 2.5));
	defaultBlend.holsterBlendType = static_cast<BlendType>(ini.GetLongValue("EquipBlend", "iHolsterBlendType", 1));
	defaultBlend.holsterTrigger = static_cast<HolsterTrigger>(ini.GetLongValue("EquipBlend", "iHolsterTrigger", 0));
	
	// Legacy support
	actionBlendSpeed = static_cast<float>(ini.GetDoubleValue("ActionBlend", "fActionBlendSpeed", 5.0));
	actionMinIntensity = defaultBlend.attack.minIntensity;
	
	// Clamp blend values (0.1 minimum to allow slow blending)
	defaultBlend.attack.blendInSpeed = std::clamp(defaultBlend.attack.blendInSpeed, 0.1f, 30.0f);
	defaultBlend.attack.blendOutSpeed = std::clamp(defaultBlend.attack.blendOutSpeed, 0.1f, 30.0f);
	defaultBlend.attack.minIntensity = std::clamp(defaultBlend.attack.minIntensity, 0.0f, 1.0f);
	defaultBlend.animationBlendInSpeed = std::clamp(defaultBlend.animationBlendInSpeed, 0.1f, 50.0f);
	defaultBlend.animationBlendOutSpeed = std::clamp(defaultBlend.animationBlendOutSpeed, 0.1f, 50.0f);
	defaultBlend.animationMinIntensity = std::clamp(defaultBlend.animationMinIntensity, 0.0f, 1.0f);
	defaultBlend.equipBlendSpeed = std::clamp(defaultBlend.equipBlendSpeed, 0.1f, 20.0f);
	defaultBlend.holsterBlendSpeed = std::clamp(defaultBlend.holsterBlendSpeed, 0.1f, 20.0f);
	
	// Menu settings
	toggleKey = static_cast<uint32_t>(ini.GetLongValue("Menu", "iToggleKey", VK_F8));
	menuWidth = static_cast<float>(ini.GetDoubleValue("Menu", "fMenuWidth", 450.0));
	menuHeight = static_cast<float>(ini.GetDoubleValue("Menu", "fMenuHeight", 600.0));
	
	// Adjustment settings
	positionStep = static_cast<float>(ini.GetDoubleValue("Adjustment", "fPositionStep", 0.05));
	rotationStep = static_cast<float>(ini.GetDoubleValue("Adjustment", "fRotationStep", 1.0));
	scaleStep = static_cast<float>(ini.GetDoubleValue("Adjustment", "fScaleStep", 0.01));
	
	// Preset folder and active preset
	presetFolder = ini.GetValue("General", "sPresetFolder", "FPWeaponAdjust");
	activePreset = ini.GetValue("General", "sActivePreset", "WeaponTypes");
	
	// Last edited weapon type (restore between sessions)
	lastEditedWeaponType = static_cast<int>(ini.GetLongValue("Editor", "iLastEditedWeaponType", 5));
	lastEditedStance = static_cast<int>(ini.GetLongValue("Editor", "iLastEditedStance", 0));
	lastEditedSneaking = ini.GetBoolValue("Editor", "bLastEditedSneaking", false);
	lastEditedJumping = ini.GetBoolValue("Editor", "bLastEditedJumping", false);
	lastEditedSprinting = ini.GetBoolValue("Editor", "bLastEditedSprinting", false);
	
	// Stances support
	enableStanceSupport = ini.GetBoolValue("Stances", "bEnableStanceSupport", true);
	
	// Check for stance mod installation
	// Stances NG uses a DLL, Dynamic Weapon Movesets uses ESP files
	bool hasStancesNGDll = std::filesystem::exists("Data/SKSE/Plugins/StancesNG.dll");
	bool hasDWMEsp = std::filesystem::exists("Data/Stances - Dynamic Weapon Movesets SE.esp");
	
	// Treat stances as installed if either mod is present (actual form lookup happens at runtime)
	stancesNGInstalled = hasStancesNGDll || hasDWMEsp;
	
	if (hasStancesNGDll) {
		logger::info("Stances NG detected - stance-specific offsets enabled");
	}
	if (hasDWMEsp) {
		logger::info("Dynamic Weapon Movesets detected - stance-specific offsets enabled");
	}
	
	logger::info("Settings loaded:");
	logger::info("  Enabled: {}", enabled);
	logger::info("  Toggle Key: {}", toggleKey);
	logger::info("  Preset Folder: {}", presetFolder);
	logger::info("  Stance mod installed: {} (enabled: {})", stancesNGInstalled, enableStanceSupport);
}

void Settings::Save()
{
	constexpr auto path = L"Data/SKSE/Plugins/FPWeaponAdjust.ini";

	CSimpleIniA ini;
	ini.SetUnicode();
	
	// General settings
	ini.SetBoolValue("General", "bEnabled", enabled);
	ini.SetBoolValue("General", "bDebugLogging", debugLogging);
	ini.SetBoolValue("General", "bRequireWeaponDrawn", requireWeaponDrawn);
	ini.SetBoolValue("General", "bShowAnimEventOverlay", showAnimEventOverlay);
	ini.SetBoolValue("General", "bShowAnimTimingOverlay", showAnimTimingOverlay);
	ini.SetValue("General", "sPresetFolder", presetFolder.c_str());
	ini.SetValue("General", "sActivePreset", activePreset.c_str());
	
	// Last edited weapon type (restore between sessions)
	ini.SetLongValue("Editor", "iLastEditedWeaponType", lastEditedWeaponType);
	ini.SetLongValue("Editor", "iLastEditedStance", lastEditedStance);
	ini.SetBoolValue("Editor", "bLastEditedSneaking", lastEditedSneaking);
	ini.SetBoolValue("Editor", "bLastEditedJumping", lastEditedJumping);
	ini.SetBoolValue("Editor", "bLastEditedSprinting", lastEditedSprinting);
	
	// Action blending toggles
	ini.SetBoolValue("ActionBlend", "bBlendDuringAttack", blendDuringAttack);
	ini.SetBoolValue("ActionBlend", "bBlendDuringBowDraw", blendDuringBowDraw);
	ini.SetBoolValue("ActionBlend", "bBlendDuringSpellCast", blendDuringSpellCast);
	ini.SetBoolValue("ActionBlend", "bBlendDuringBlock", blendDuringBlock);
	ini.SetBoolValue("ActionBlend", "bBlendDuringAnimation", blendDuringAnimation);
	ini.SetBoolValue("ActionBlend", "bBlendDuringSprint", blendDuringSprint);
	
	// Default blend settings (save attack config to legacy INI keys)
	ini.SetDoubleValue("ActionBlend", "fBlendInSpeed", defaultBlend.attack.blendInSpeed);
	ini.SetLongValue("ActionBlend", "iBlendInType", static_cast<long>(defaultBlend.attack.blendInType));
	ini.SetDoubleValue("ActionBlend", "fBlendOutSpeed", defaultBlend.attack.blendOutSpeed);
	ini.SetLongValue("ActionBlend", "iBlendOutType", static_cast<long>(defaultBlend.attack.blendOutType));
	ini.SetDoubleValue("ActionBlend", "fActionMinIntensity", defaultBlend.attack.minIntensity);
	
	// Animation blend settings
	ini.SetDoubleValue("AnimationBlend", "fAnimationBlendInSpeed", defaultBlend.animationBlendInSpeed);
	ini.SetDoubleValue("AnimationBlend", "fAnimationBlendOutSpeed", defaultBlend.animationBlendOutSpeed);
	ini.SetLongValue("AnimationBlend", "iAnimationBlendType", static_cast<long>(defaultBlend.animationBlendType));
	ini.SetDoubleValue("AnimationBlend", "fAnimationMinIntensity", defaultBlend.animationMinIntensity);
	
	// Equip/holster blend settings
	ini.SetDoubleValue("EquipBlend", "fEquipBlendSpeed", defaultBlend.equipBlendSpeed);
	ini.SetLongValue("EquipBlend", "iEquipBlendType", static_cast<long>(defaultBlend.equipBlendType));
	ini.SetLongValue("EquipBlend", "iEquipTrigger", static_cast<long>(defaultBlend.equipTrigger));
	ini.SetDoubleValue("EquipBlend", "fHolsterBlendSpeed", defaultBlend.holsterBlendSpeed);
	ini.SetLongValue("EquipBlend", "iHolsterBlendType", static_cast<long>(defaultBlend.holsterBlendType));
	ini.SetLongValue("EquipBlend", "iHolsterTrigger", static_cast<long>(defaultBlend.holsterTrigger));
	
	// Menu settings
	ini.SetLongValue("Menu", "iToggleKey", static_cast<long>(toggleKey));
	ini.SetDoubleValue("Menu", "fMenuWidth", menuWidth);
	ini.SetDoubleValue("Menu", "fMenuHeight", menuHeight);
	
	// Adjustment settings
	ini.SetDoubleValue("Adjustment", "fPositionStep", positionStep);
	ini.SetDoubleValue("Adjustment", "fRotationStep", rotationStep);
	ini.SetDoubleValue("Adjustment", "fScaleStep", scaleStep);
	
	// Stances support
	ini.SetBoolValue("Stances", "bEnableStanceSupport", enableStanceSupport);
	
	ini.SaveFile(path);
	
	logger::info("Settings saved");
}

