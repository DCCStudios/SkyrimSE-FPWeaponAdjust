#pragma once

// Blend curve types for smooth transitions
enum class BlendType : uint8_t
{
	Linear = 0,      // Simple linear interpolation
	Sinusoidal,      // Smooth sine curve (ease-in-out)
	Cubic,           // Cubic ease-in-out
	Exponential,     // Exponential ease-in-out
	Quadratic,       // Quadratic ease-in-out
	Elastic          // Bouncy elastic effect
};

// Stance types for Stances NG integration
enum class Stance : uint8_t
{
	Neutral = 0,
	Low,
	Mid,
	High,
	COUNT
};

// Get display name for blend type
inline const char* GetBlendTypeName(BlendType type)
{
	switch (type) {
	case BlendType::Linear: return "Linear";
	case BlendType::Sinusoidal: return "Sinusoidal";
	case BlendType::Cubic: return "Cubic";
	case BlendType::Exponential: return "Exponential";
	case BlendType::Quadratic: return "Quadratic";
	case BlendType::Elastic: return "Elastic";
	default: return "Linear";
	}
}

// Get display name for stance
inline const char* GetStanceName(Stance stance)
{
	switch (stance) {
	case Stance::Neutral: return "Neutral";
	case Stance::Low: return "Low";
	case Stance::Mid: return "Mid";
	case Stance::High: return "High";
	default: return "Neutral";
	}
}

// Apply blend curve to a 0-1 value
inline float ApplyBlendCurve(float t, BlendType type)
{
	t = std::clamp(t, 0.0f, 1.0f);
	
	switch (type) {
	case BlendType::Linear:
		return t;
		
	case BlendType::Sinusoidal:
		// Sine ease-in-out
		return 0.5f * (1.0f - std::cos(t * 3.14159265f));
		
	case BlendType::Cubic:
		// Cubic ease-in-out
		return t < 0.5f 
			? 4.0f * t * t * t 
			: 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) / 2.0f;
		
	case BlendType::Exponential:
		// Exponential ease-in-out
		if (t == 0.0f) return 0.0f;
		if (t == 1.0f) return 1.0f;
		return t < 0.5f
			? std::pow(2.0f, 20.0f * t - 10.0f) / 2.0f
			: (2.0f - std::pow(2.0f, -20.0f * t + 10.0f)) / 2.0f;
		
	case BlendType::Quadratic:
		// Quadratic ease-in-out
		return t < 0.5f 
			? 2.0f * t * t 
			: 1.0f - std::pow(-2.0f * t + 2.0f, 2.0f) / 2.0f;
		
	case BlendType::Elastic:
		// Elastic ease-out
		if (t == 0.0f) return 0.0f;
		if (t == 1.0f) return 1.0f;
		return std::pow(2.0f, -10.0f * t) * std::sin((t * 10.0f - 0.75f) * 2.094395f) + 1.0f;
		
	default:
		return t;
	}
}

// Blend back trigger mode - which event starts the blend back to offset
enum class BlendBackTrigger : uint8_t {
	None = 0,           // Use action state (inAction becoming false)
	
	// Attack triggers
	AttackWinStart = 1, // Blend back when attack hits
	AttackWinEnd = 2,   // Blend back when recovery window ends
	PowerAttackEndingSoon = 8, // SBF_PowerAttackEndingSoon (State Behavior Framework) - ~0.5s before power attack ends
	
	// Bow triggers
	BowRelease = 3,     // Blend back when arrow is released
	
	// Magic triggers  
	SpellFire = 4,      // Blend back when spell fires
	
	// Block triggers
	BlockStop = 5,      // Blend back when blockStop fires
	BlockAttackStop = 9, // Blend back when attackStop fires during blocking (parry/timed block)
	
	// Shield Bash triggers
	BashStop = 7,       // Blend back when bashStop fires (for shield bash action)
	
	// Sprint triggers
	SprintStop = 6,     // Blend back when sprint ends (same as None for sprint)
	
	// Recoil triggers (Precision mod)
	AttackStop = 10     // Blend back when attackStop fires (recoil ends)
};

// Trigger events for equip blend (drawing weapon)
enum class EquipTrigger : uint8_t {
	StateChange = 0,    // Use IsWeaponDrawn() state change (default)
	BeginWeaponDraw = 1, // BeginWeaponDraw event - when draw animation starts
	WeaponDraw = 2       // WeaponDraw event - when draw animation completes
};

// Trigger events for holster blend (sheathing weapon)
enum class HolsterTrigger : uint8_t {
	StateChange = 0,      // Use !IsWeaponDrawn() state change (default)
	PitchOverrideStart = 1, // pitchOverrideStart - early sheathe event
	WeaponSheathe = 2,     // weaponSheathe - sheathe animation event
	UnequipOut = 3         // Unequip_Out - unequip animation event
};

// Get display name for equip trigger
inline const char* GetEquipTriggerName(EquipTrigger trigger)
{
	switch (trigger) {
	case EquipTrigger::StateChange: return "State Change";
	case EquipTrigger::BeginWeaponDraw: return "BeginWeaponDraw";
	case EquipTrigger::WeaponDraw: return "WeaponDraw";
	default: return "State Change";
	}
}

// Get display name for holster trigger
inline const char* GetHolsterTriggerName(HolsterTrigger trigger)
{
	switch (trigger) {
	case HolsterTrigger::StateChange: return "State Change";
	case HolsterTrigger::PitchOverrideStart: return "PitchOverrideStart";
	case HolsterTrigger::WeaponSheathe: return "WeaponSheathe";
	case HolsterTrigger::UnequipOut: return "Unequip_Out";
	default: return "State Change";
	}
}

// Settings for a single action type (attack, block, bow, magic, sprint)
// Speed values: 1.0 = takes 1 second, 2.0 = takes 0.5 seconds, 0.5 = takes 2 seconds
struct ActionBlendConfig
{
	float blendInSpeed{ 5.0f };          // How fast to blend OUT of offset when action starts
	float blendOutSpeed{ 3.0f };         // How fast to blend BACK to offset when action ends
	BlendType blendInType{ BlendType::Sinusoidal };
	BlendType blendOutType{ BlendType::Sinusoidal };
	float minIntensity{ 0.0f };          // Minimum offset intensity during this action (0 = fully disabled)
	
	// Event-based blend back (primarily for attacks)
	BlendBackTrigger blendBackTrigger{ BlendBackTrigger::None };
	float blendBackEventDelay{ 0.0f };   // Delay after trigger event before blending back
};

// Blend settings for a weapon/weapon type
struct BlendSettings
{
	// Per-action blend configurations
	ActionBlendConfig attack;       // Regular melee attacks
	ActionBlendConfig powerAttack;  // Power attacks (uses SBF event automatically)
	ActionBlendConfig block;        // Blocking (holding block)
	ActionBlendConfig shieldBash;   // Shield bash attack
	ActionBlendConfig bow;          // Bow draw/release
	ActionBlendConfig magic;        // Spell casting
	ActionBlendConfig sprint;       // Sprinting
	ActionBlendConfig recoil{ 5.0f, 3.0f, BlendType::Sinusoidal, BlendType::Sinusoidal, 0.0f, BlendBackTrigger::AttackStop, 0.0f };  // Precision mod recoil (uses AttackStop trigger)
	
	// Scripted/idle animation blend settings (separate, fast by default)
	float animationBlendInSpeed{ 8.0f };
	float animationBlendOutSpeed{ 6.0f };
	BlendType animationBlendType{ BlendType::Linear };
	float animationMinIntensity{ 0.0f };
	
	// Equip/holster blend settings (weapon draw/sheath transitions)
	// These should match the draw/sheath animation length (~0.5-1.0 seconds)
	float equipBlendSpeed{ 2.0f };       // ~500ms to blend IN when drawing weapon
	BlendType equipBlendType{ BlendType::Sinusoidal };
	EquipTrigger equipTrigger{ EquipTrigger::StateChange };  // When to start equip blend
	float holsterBlendSpeed{ 2.5f };     // ~400ms to blend OUT when sheathing weapon
	BlendType holsterBlendType{ BlendType::Sinusoidal };
	HolsterTrigger holsterTrigger{ HolsterTrigger::PitchOverrideStart }; // When to start holster blend
	
	// Sneak blend settings (transition between normal and sneaking offsets)
	float sneakBlendSpeed{ 3.0f };       // Speed to blend between normal and sneak offsets
	BlendType sneakBlendType{ BlendType::Sinusoidal };
	
	// Jump blend settings (transition to jump offsets during jumping)
	float jumpBlendSpeed{ 6.0f };        // Speed to blend into jump offset (faster than sneak)
	BlendType jumpBlendType{ BlendType::Sinusoidal };
	
	// Sprint blend settings (transition to sprint offset while sprinting)
	float sprintBlendSpeed{ 5.0f };           // Legacy: Speed to blend into sprint offset (kept for migration)
	BlendType sprintBlendType{ BlendType::Sinusoidal }; // Legacy: kept for migration
	
	// Sprint offset blend settings (separate in/out)
	float sprintBlendInSpeed{ 5.0f };         // Speed to blend INTO sprint offset
	float sprintBlendOutSpeed{ 5.0f };        // Speed to blend OUT of sprint offset (back to normal)
	BlendType sprintBlendInType{ BlendType::Sinusoidal };  // Curve for blending into sprint offset
	BlendType sprintBlendOutType{ BlendType::Sinusoidal }; // Curve for blending out of sprint offset
	
	// GPMA (Offset Movement Animation) blend settings
	float gpmaBlendInSpeed{ 6.0f };      // Speed to blend out offsets when GPMA starts
	float gpmaBlendOutSpeed{ 4.0f };     // Speed to blend back in offsets when GPMA ends
	BlendType gpmaBlendType{ BlendType::Sinusoidal };
	
	// Paraglider blend settings (Loki's Skyrim Paraglider mod)
	float paraglideBlendInSpeed{ 12.0f };   // Speed to blend out offsets when paragliding starts (fast)
	float paraglideBlendOutSpeed{ 5.0f };   // Speed to blend back in offsets when landing
	BlendType paraglideBlendType{ BlendType::Sinusoidal };
	
	// Weapon inspect blend settings (1st Person Weapon Check mod)
	float weaponInspectBlendInSpeed{ 6.0f };   // Speed to blend out offsets when inspect starts
	float weaponInspectBlendOutSpeed{ 4.0f };  // Speed to blend back in offsets when inspect ends
	BlendType weaponInspectBlendType{ BlendType::Sinusoidal };
	
	// Stance blend settings (transition between stance offsets)
	float stanceBlendSpeed{ 4.0f };      // Speed to blend between stance offsets
	BlendType stanceBlendType{ BlendType::Sinusoidal };
	
	// Per-weapon action blend toggles (which actions trigger blend-out for this weapon)
	bool blendDuringAttack{ true };         // Blend out during melee attacks
	bool blendDuringBowDraw{ true };        // Blend out while drawing bow
	bool blendDuringSpellCast{ true };      // Blend out during spell casting
	bool blendDuringBlock{ true };          // Blend out while blocking
	bool blendDuringSprint{ true };         // Blend out while sprinting
	bool blendDuringAnimation{ true };      // Blend out during scripted/idle animations
	
	// Initialize with sensible defaults for each action type
	BlendSettings()
	{
		// Attack: use AttackWinStart for blend-back (regular attacks) - starts at hit
		attack.blendInSpeed = 5.0f;
		attack.blendOutSpeed = 3.0f;
		attack.blendBackTrigger = BlendBackTrigger::AttackWinStart;
		attack.blendBackEventDelay = 0.0f;
		
		// Power Attack: slower blend, uses SBF event automatically
		powerAttack.blendInSpeed = 4.0f;
		powerAttack.blendOutSpeed = 2.5f;
		powerAttack.blendBackTrigger = BlendBackTrigger::None;  // Uses SBF automatically
		powerAttack.blendBackEventDelay = 0.0f;
		
		// Block: faster blend in/out, use AttackStop during block for blend-back (parry/timed block)
		block.blendInSpeed = 8.0f;
		block.blendOutSpeed = 6.0f;
		block.blendBackTrigger = BlendBackTrigger::BlockAttackStop;  // Blend back when attackStop fires during blocking
		block.blendBackEventDelay = 0.0f;
		
		// Shield Bash: separate action, uses bashStop event
		shieldBash.blendInSpeed = 8.0f;
		shieldBash.blendOutSpeed = 6.0f;
		shieldBash.blendBackTrigger = BlendBackTrigger::BashStop;
		shieldBash.blendBackEventDelay = 0.0f;
		
		// Bow: slower for draw, faster for release - use arrowRelease as trigger
		bow.blendInSpeed = 4.0f;
		bow.blendOutSpeed = 5.0f;
		bow.blendBackTrigger = BlendBackTrigger::BowRelease;  // arrowRelease event
		bow.blendBackEventDelay = 0.0f;
		
		// Magic: moderate speeds
		magic.blendInSpeed = 6.0f;
		magic.blendOutSpeed = 4.0f;
		
		// Sprint: very fast blend
		sprint.blendInSpeed = 10.0f;
		sprint.blendOutSpeed = 8.0f;
	}
};

// Position and rotation offset for a weapon
struct WeaponOffset
{
	// Position offset (units)
	float posX{ 0.0f };
	float posY{ 0.0f };
	float posZ{ 0.0f };
	
	// Rotation offset (degrees)
	float rotX{ 0.0f };
	float rotY{ 0.0f };
	float rotZ{ 0.0f };
	
	// Scale multiplier
	float scale{ 1.0f };
	
	// Per-offset blend settings
	BlendSettings blend;
	
	bool HasOffset() const
	{
		return std::abs(posX) > 0.001f || std::abs(posY) > 0.001f || std::abs(posZ) > 0.001f ||
		       std::abs(rotX) > 0.001f || std::abs(rotY) > 0.001f || std::abs(rotZ) > 0.001f ||
		       std::abs(scale - 1.0f) > 0.001f;
	}
	
	void Reset()
	{
		posX = posY = posZ = 0.0f;
		rotX = rotY = rotZ = 0.0f;
		scale = 1.0f;
		// Don't reset blend settings
	}
	
	void ResetAll()
	{
		Reset();
		blend = BlendSettings{};
	}
};

// JSON serialization for BlendSettings
void to_json(json& j, const BlendSettings& b);
void from_json(const json& j, BlendSettings& b);

// JSON serialization for WeaponOffset
void to_json(json& j, const WeaponOffset& o);
void from_json(const json& j, WeaponOffset& o);

// Migration helpers - check if JSON is missing new fields that were added in recent updates
bool BlendSettingsNeedsMigration(const json& j);
bool WeaponOffsetNeedsMigration(const json& j);

class Settings
{
public:
	static Settings* GetSingleton()
	{
		static Settings singleton;
		return &singleton;
	}

	void Load();
	void Save();
	
	// General settings
	bool enabled{ true };
	bool debugLogging{ false };
	bool requireWeaponDrawn{ true };  // Only apply when weapon is drawn
	bool showAnimEventOverlay{ false }; // Show animation events overlay in corner of screen
	bool showAnimTimingOverlay{ false }; // Show animation timing/duration overlay
	
	// Action blending defaults - individual weapons can override
	bool blendDuringAttack{ true };         // Blend out during melee attacks
	bool blendDuringBowDraw{ true };        // Blend out while drawing bow
	bool blendDuringSpellCast{ true };      // Blend out during spell casting
	bool blendDuringBlock{ true };          // Blend out while blocking
	bool blendDuringAnimation{ true };      // Blend out during scripted/idle animations
	bool blendDuringSprint{ true };         // Blend out while sprinting
	
	// Default blend settings (used when weapon-specific settings not defined)
	BlendSettings defaultBlend;
	
	// Legacy settings for backwards compatibility (now in defaultBlend)
	float actionBlendSpeed{ 5.0f };         // Deprecated: use defaultBlend
	float actionMinIntensity{ 0.0f };       // Deprecated: use defaultBlend
	
	// Menu settings
	uint32_t toggleKey{ VK_F8 };     // Key to toggle adjustment menu
	float menuWidth{ 450.0f };
	float menuHeight{ 600.0f };
	
	// Adjustment settings
	float positionStep{ 0.05f };     // Position adjustment step
	float rotationStep{ 1.0f };      // Rotation adjustment step
	float scaleStep{ 0.01f };        // Scale adjustment step
	
	// Preset folder path (relative to Data/SKSE/Plugins/)
	std::string presetFolder{ "FPWeaponAdjust" };
	
	// Active weapon type preset (filename without .json extension)
	std::string activePreset{ "WeaponTypes" };
	
	// Last edited weapon type/stance (persisted between sessions)
	int lastEditedWeaponType{ 5 };    // RE::WEAPON_TYPE, default to TwoHandSword (5)
	int lastEditedStance{ 0 };        // Stance enum, default to Neutral (0)
	bool lastEditedSneaking{ false }; // Whether editing sneak offsets
	bool lastEditedJumping{ false };  // Whether editing jump offsets
	bool lastEditedSprinting{ false }; // Whether editing sprint offsets
	
	// Stances NG integration
	bool stancesNGInstalled{ false };     // Detected at runtime
	bool enableStanceSupport{ true };     // User setting to enable/disable
	
	// Native EditorID Fix integration (required for reliable EditorID lookups)
	bool nativeEditorIDFixInstalled{ false };  // Detected at runtime

private:
	Settings() = default;
	Settings(const Settings&) = delete;
	Settings(Settings&&) = delete;
	~Settings() = default;

	Settings& operator=(const Settings&) = delete;
	Settings& operator=(Settings&&) = delete;
};

