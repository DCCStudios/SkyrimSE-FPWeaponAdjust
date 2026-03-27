#pragma once

#include "Settings.h"

// Debug logging macro - zero overhead when debug logging is disabled
#define FPWA_DEBUG_LOG(fmt, ...) \
	do { \
		if (auto* s = Settings::GetSingleton(); s->debugLogging) [[unlikely]] { \
			logger::info(fmt __VA_OPT__(,) __VA_ARGS__); \
		} \
	} while (false)

// Weapon type names for display and file naming
struct WeaponTypeInfo
{
	RE::WEAPON_TYPE type;
	const char* name;
	const char* displayName;
};

// Animation event types for precise action tracking
enum class AnimEventType : uint8_t
{
	None = 0,
	
	// Melee attack events
	WeaponSwing,        // weaponSwing - right hand swing
	WeaponLeftSwing,    // weaponLeftSwing - left hand swing
	PreHitFrame,        // preHitFrame - just before hit
	HitFrame,           // HitFrame - actual hit
	AttackWinStart,     // AttackWinStart - attack window opens (right hand)
	AttackWinStartLeft, // AttackWinStartLeft - attack window opens (left hand)
	AttackWinEnd,       // AttackWinEnd - attack window closes (right hand)
	AttackWinEndLeft,   // AttackWinEndLeft - attack window closes (left hand)
	AttackStop,         // attackStop - attack animation ends
	PowerAttackStop,    // PowerAttackStop - power attack ends
	
	// Power attack start events (trigger attack state like weaponSwing)
	AttackStart,        // attackStart - generic attack start
	AttackStartLeft,    // attackStartLeft - left hand attack start  
	AttackPowerStart,   // attackPowerStart* - power attack start (various directions)
	
	// State Behavior Framework events
	SBF_PowerAttackEndingSoon, // SBF_PowerAttackEndingSoon - fires ~0.5s before power attack ends
	SBF_NormalAttackStart, // SBF_NormalAttackStart - normal attack initiated (before swing)
	
	// Block events
	BlockStart,         // blockStartOut - block starts
	BlockStop,          // blockStop - block ends
	BashAttack,         // bashAttack or SoundPlay.NPCHumanCombatShieldBash
	SBF_BashStart,      // SBF_BashStart - State Behavior Framework bash start event
	BashStop,           // bashStop - shield bash ends
	BashExit,           // bashExit - alternative shield bash end event
	
	// Recoil events (Precision mod)
	RecoilStart,        // recoilStart - first person recoil
	RecoilLargeStart,   // recoilLargeStart - vanilla recoil  
	CollisionRecoil,    // Collision_Recoil - Precision third person recoil
	CollisionRecoilStop, // Collision_RecoilStop - player cancelled recoil
	
	// Bow events
	BowDraw,            // bowDraw - start drawing bow
	BowDrawStart,       // bowDrawStart - draw animation begins
	BowDrawn,           // BowDrawn - bow fully drawn
	BowRelease,         // BowRelease - bow released
	ArrowRelease,       // arrowRelease - arrow released
	BowEnd,             // bowEnd - bow animation ends
	BowReset,           // bowReset - bow reset to idle
	ArrowAttach,        // arrowAttach - arrow attached
	ArrowDetach,        // arrowDetach - arrow detached
	
	// Magic events
	BeginCastRight,     // BeginCastRight - right hand cast starts
	BeginCastLeft,      // BeginCastLeft - left hand cast starts
	BeginCastVoice,     // BeginCastVoice - shout starts
	SpellFire,          // MRh_SpellFire_Event / MLh_SpellFire_Event
	CastStop,           // CastStop - casting stops
	InterruptCast,      // InterruptCast - casting/action interrupted (cancel detection)
	
	// Weapon equip events
	WeaponDraw,         // weaponDraw - weapon draw complete
	BeginWeaponDraw,    // BeginWeaponDraw - begin draw animation
	WeaponSheathe,      // weaponSheathe - sheathe animation
	PitchOverrideStart, // pitchOverrideStart - early sheathe event
	UnequipOut,         // Unequip_Out - unequip animation event
	
	// Movement events
	SprintStart,        // tailSprint - sprint starts
	SprintStop,         // SprintStop - sprint stops
	StartAnimatedCameraDelta, // StartAnimatedCameraDelta - camera enters sprint mode (sprint start)
	EndAnimatedCameraDelta, // EndAnimatedCameraDelta - camera returns to normal (sprint end)
	JumpUp,             // JumpUp - jump starts
	JumpFall,           // JumpFall - falling
	JumpDown,           // JumpDown - landing
	
	// Combat state transitions
	TailCombatIdle,     // tailCombatIdle - return to combat idle
	TailCombatState,    // tailCombatState - enter combat state
	SBF_ReadyStart,     // SBF_ReadyStart - player returned to ready/idle state
	
	// GPMA (Offset Movement Animation) events
	OffsetGPMA,         // OffsetGPMA - starts additive animation
	OffsetGPMAStop,     // OffsetGPMAStop - stops additive animation
	
	// Paraglider events (Loki's Skyrim Paraglider mod)
	StartPara,          // StartPara - paragliding begins
	EndPara,            // EndPara - paragliding ends (landing)
	
	// Generic
	IdleStop,           // When an idle animation ends
	COUNT
};

// Tracked animation event with timestamp
struct TrackedAnimEvent
{
	AnimEventType type{ AnimEventType::None };
	float timestamp{ 0.0f };      // When the event occurred (game time)
	bool active{ false };         // Whether this event is currently "active"
};

// Recent animation event for overlay display
struct RecentAnimEvent
{
	std::string name;             // Event name string
	float timestamp{ 0.0f };      // When the event occurred
};

// Maximum events to show in overlay
constexpr size_t MAX_OVERLAY_EVENTS = 15;

// Offset variant type (which state this offset applies to)
enum class OffsetVariant : uint8_t
{
	Normal = 0,      // Default offset (grounded, not sneaking, not sprinting)
	Sneak = 1,       // While sneaking (grounded)
	NormalJump = 2,  // Jumping while not sneaking
	SneakJump = 3,   // Jumping while sneaking
	Sprint = 4       // While sprinting (overrides sneak)
};

// Key for stance-specific offset storage
struct StanceOffsetKey
{
	RE::WEAPON_TYPE type;
	Stance stance;
	OffsetVariant variant{ OffsetVariant::Normal };
	
	// Legacy compatibility helpers
	bool isSneaking() const { return variant == OffsetVariant::Sneak || variant == OffsetVariant::SneakJump; }
	bool isJumping() const { return variant == OffsetVariant::NormalJump || variant == OffsetVariant::SneakJump; }
	bool isSprinting() const { return variant == OffsetVariant::Sprint; }
	
	bool operator==(const StanceOffsetKey& other) const
	{
		return type == other.type && stance == other.stance && variant == other.variant;
	}
};

// Hash function for StanceOffsetKey
struct StanceOffsetKeyHash
{
	std::size_t operator()(const StanceOffsetKey& key) const
	{
		return std::hash<int>()(static_cast<int>(key.type)) ^ 
		       (std::hash<int>()(static_cast<int>(key.stance)) << 8) ^
		       (std::hash<int>()(static_cast<int>(key.variant)) << 16);
	}
};

// Key for specific weapon + stance offset storage
struct SpecificWeaponStanceKey
{
	std::string editorID;
	Stance stance;
	OffsetVariant variant{ OffsetVariant::Normal };
	
	// Legacy compatibility helpers
	bool isSneaking() const { return variant == OffsetVariant::Sneak || variant == OffsetVariant::SneakJump; }
	bool isJumping() const { return variant == OffsetVariant::NormalJump || variant == OffsetVariant::SneakJump; }
	bool isSprinting() const { return variant == OffsetVariant::Sprint; }
	
	bool operator==(const SpecificWeaponStanceKey& other) const
	{
		return editorID == other.editorID && stance == other.stance && variant == other.variant;
	}
};

// Hash function for SpecificWeaponStanceKey
struct SpecificWeaponStanceKeyHash
{
	std::size_t operator()(const SpecificWeaponStanceKey& key) const
	{
		return std::hash<std::string>()(key.editorID) ^ 
		       (std::hash<int>()(static_cast<int>(key.stance)) << 8) ^
		       (std::hash<int>()(static_cast<int>(key.variant)) << 16);
	}
};

// Custom weapon type mapping (keyword-based detection)
struct CustomWeaponMapping
{
	std::vector<std::string> keywordEditorIDs;  // Keyword EditorIDs to match (all must be present)
	std::vector<RE::BGSKeyword*> keywords;       // Resolved keyword forms (populated at runtime)
	std::string displayName;                      // Display name for UI and storage
	
	// Check if a weapon matches this mapping (has all required keywords)
	bool Matches(RE::TESObjectWEAP* a_weapon) const
	{
		if (!a_weapon || keywords.empty()) return false;
		for (auto* keyword : keywords) {
			if (!keyword || !a_weapon->HasKeyword(keyword)) {
				return false;
			}
		}
		return true;
	}
	
	// Comparison for sorting (more keywords = higher priority)
	bool operator<(const CustomWeaponMapping& other) const
	{
		return keywords.size() > other.keywords.size();  // Descending order
	}
};

// Key for custom weapon type offset storage
struct CustomWeaponTypeOffsetKey
{
	std::string customTypeName;
	Stance stance;
	OffsetVariant variant{ OffsetVariant::Normal };
	
	bool operator==(const CustomWeaponTypeOffsetKey& other) const
	{
		return customTypeName == other.customTypeName && 
		       stance == other.stance && 
		       variant == other.variant;
	}
};

// Hash function for CustomWeaponTypeOffsetKey
struct CustomWeaponTypeOffsetKeyHash
{
	std::size_t operator()(const CustomWeaponTypeOffsetKey& key) const
	{
		return std::hash<std::string>()(key.customTypeName) ^ 
		       (std::hash<int>()(static_cast<int>(key.stance)) << 8) ^
		       (std::hash<int>()(static_cast<int>(key.variant)) << 16);
	}
};

class WeaponAdjustManager : public RE::BSTEventSink<RE::BSAnimationGraphEvent>,
                            public RE::BSTEventSink<RE::InputEvent*>
{
public:
	static WeaponAdjustManager* GetSingleton()
	{
		static WeaponAdjustManager singleton;
		return &singleton;
	}
	
	// Initialize the manager
	void Init();
	
	// Called when a save game is loaded (triggers Stances NG initialization)
	void OnSaveLoaded();
	
	// Register for animation events from player
	void RegisterAnimationEvents();
	
	// Calculate offsets and blend factors (called from Main Update Hook)
	// This ONLY calculates - does not modify skeleton
	void CalculateOffsets(float a_delta);
	
	// Apply the calculated transform to skeleton (called from UpdateFirstPerson Hook)
	// This runs AFTER game animations, so modifications persist (frame-gen safe)
	void ApplyDeferredTransform();
	
	// Legacy function - now calls CalculateOffsets for backwards compatibility
	void ApplyOffsets(float a_delta);
	
	// Get/Set offset for weapon type (with optional stance and variant)
	// a_forEditing: if true, creates a new entry for the stance instead of falling back to Neutral
	WeaponOffset& GetWeaponTypeOffset(RE::WEAPON_TYPE a_type, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal, bool a_forEditing = false);
	void SetWeaponTypeOffset(RE::WEAPON_TYPE a_type, const WeaponOffset& a_offset, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal);
	bool HasWeaponTypeOffset(RE::WEAPON_TYPE a_type, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal) const;
	
	// Get/Set offset for custom keyword-based weapon type (with optional stance and variant)
	// a_forEditing: if true, creates a new entry for the stance instead of falling back to Neutral
	WeaponOffset& GetCustomWeaponTypeOffset(const std::string& a_customTypeName, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal, bool a_forEditing = false);
	void SetCustomWeaponTypeOffset(const std::string& a_customTypeName, const WeaponOffset& a_offset, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal);
	bool HasCustomWeaponTypeOffset(const std::string& a_customTypeName, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal) const;
	
	// Custom weapon type mappings
	void LoadCustomWeaponMappings();  // Load all mapping files from WeaponTypeMappings folder
	const std::vector<CustomWeaponMapping>& GetCustomWeaponMappings() const { return customWeaponMappings; }
	std::vector<std::string> GetCustomWeaponTypeNames() const;  // Get list of all custom type display names
	
	// Get/Set offset for specific weapon by EditorID (with optional stance and variant)
	WeaponOffset& GetSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal);
	void SetSpecificWeaponOffset(const std::string& a_editorID, const WeaponOffset& a_offset, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal);
	bool HasSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal) const;
	void RemoveSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance = Stance::Neutral, OffsetVariant a_variant = OffsetVariant::Normal);
	
	// Get the currently equipped weapon info
	struct EquippedWeaponInfo
	{
		bool hasWeapon{ false };
		RE::WEAPON_TYPE type{ RE::WEAPON_TYPE::kHandToHandMelee };
		std::string editorID;
		std::string displayName;
		RE::FormID formID{ 0 };
		std::string customTypeName;  // If non-empty, this is a custom keyword-based type
		
		// Check if this is a custom weapon type
		bool IsCustomType() const { return !customTypeName.empty(); }
	};
	EquippedWeaponInfo GetEquippedWeaponInfo() const;
	
	// Get current stance from Stances NG (returns Neutral if mod not installed)
	Stance GetCurrentStance() const;
	
	// Check if Stances NG is available
	bool IsStancesNGAvailable() const;
	
	// Get stance spell detection info (for debug display)
	struct StanceDetectionInfo {
		bool highFound{ false };
		bool midFound{ false };
		bool lowFound{ false };
		bool initialized{ false };
	};
	StanceDetectionInfo GetStanceDetectionInfo() const;
	
	// Get the active offset for the current weapon and stance (specific > type > none)
	const WeaponOffset& GetActiveOffset() const;
	WeaponOffset& GetActiveOffsetMutable();
	
	// Session vs Saved state
	void MarkDirty() { isDirty = true; }
	void ClearDirty() { isDirty = false; }
	bool IsDirty() const { return isDirty; }
	
	// Get current blend factors for display
	float GetCurrentActionBlendFactor() const { return actionBlendFactor; }
	float GetCurrentAnimationBlendFactor() const { return animationBlendFactor; }
	float GetCurrentEquipBlendFactor() const { return equipBlendFactor; }
	float GetCurrentBlendFactor() const { return std::min({actionBlendFactor, animationBlendFactor, equipBlendFactor}); }
	
	// Get current blend state
	bool IsInAction() const { return inAction; }
	bool IsInAnimation() const { return inAnimation; }
	bool IsWeaponDrawn() const { return weaponDrawn; }
	bool IsSneaking() const { return isSneaking; }
	bool IsJumping() const { return isJumping; }
	bool IsSprintingForOffset() const { return isSprintingForOffset; }
	float GetCurrentSneakBlendFactor() const { return sneakBlendFactor; }
	float GetCurrentJumpBlendFactor() const { return jumpBlendFactor; }
	float GetCurrentSprintBlendFactor() const { return sprintBlendFactor; }
	float GetCurrentParaglideBlendFactor() const { return paraglideBlendFactor; }
	float GetCurrentWeaponInspectBlendFactor() const { return weaponInspectBlendFactor; }
	bool IsParagliding() const { return paraglideActive; }
	bool IsWeaponInspecting() const { return weaponInspectActive; }
	
	// Animation timing info struct (public for overlay access)
	struct AnimTimingInfo {
		std::string eventName;         // Name of the animation/event
		float startTime{ 0.0f };       // When it started (game time)
		float graphElapsed{ 0.0f };    // Elapsed time from graph variable
		float graphDuration{ 0.0f };   // Duration from graph (if available)
		bool active{ false };
	};
	
	// Get animation timing info for overlay
	const AnimTimingInfo& GetCurrentAnimTiming() const { return currentAnimTiming; }
	void UpdateAnimTimingOverlay();  // Called each frame to update timing display
	
	// Get last animation event info (for debugging/display)
	AnimEventType GetLastAnimEvent() const { return lastAnimEvent; }
	float GetTimeSinceLastEvent() const;
	const char* GetAnimEventName(AnimEventType a_type) const;
	
	// Get recent animation events for overlay display
	const std::deque<RecentAnimEvent>& GetRecentEvents() const { return recentEvents; }
	float GetCurrentGameTime() const { return currentGameTime; }
	
	// Preset management
	void SaveWeaponTypePresets();
	void SaveSingleWeaponTypePreset(RE::WEAPON_TYPE a_type);  // Save just one weapon type
	void LoadWeaponTypePresets();
	void SaveSpecificWeaponPreset(const std::string& a_editorID);
	void LoadSpecificWeaponPreset(const std::string& a_editorID);
	void LoadAllPresets();
	
	// Weapon type preset switching
	std::vector<std::string> GetAvailablePresets() const;  // List all .json in folder (excluding Weapons/)
	void SwitchToPreset(const std::string& a_presetName);  // Load and switch to a different preset
	void SavePresetAs(const std::string& a_presetName);    // Save current offsets to a new preset file
	std::string GetActivePresetName() const;               // Get currently active preset name
	
	// Get preset folder path
	std::filesystem::path GetPresetFolderPath() const;
	std::filesystem::path GetWeaponTypePresetsPath() const;
	std::filesystem::path GetWeaponTypePresetsPath(const std::string& a_presetName) const;  // Specific preset
	std::filesystem::path GetSpecificWeaponPresetPath(const std::string& a_editorID) const;
	
	// List all saved specific weapon presets
	std::vector<std::string> GetSavedSpecificWeaponPresets() const;
	
	// Weapon type info helpers
	static const char* GetWeaponTypeName(RE::WEAPON_TYPE a_type);
	static const char* GetWeaponTypeDisplayName(RE::WEAPON_TYPE a_type);
	static const std::vector<WeaponTypeInfo>& GetAllWeaponTypes();

protected:
	// Animation graph event handler
	RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>* a_eventSource) override;
	
	// Input event handler (for detecting activate key to poll GPMA variable)
	RE::BSEventNotifyControl ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>* a_eventSource) override;

private:
	WeaponAdjustManager() = default;
	~WeaponAdjustManager() = default;
	WeaponAdjustManager(const WeaponAdjustManager&) = delete;
	WeaponAdjustManager(WeaponAdjustManager&&) = delete;
	WeaponAdjustManager& operator=(const WeaponAdjustManager&) = delete;
	WeaponAdjustManager& operator=(WeaponAdjustManager&&) = delete;
	
	// Per-weapon-type offsets with stance (type + stance -> offset)
	std::unordered_map<StanceOffsetKey, WeaponOffset, StanceOffsetKeyHash> weaponTypeOffsets;
	
	// Per-specific-weapon offsets with stance (editorID + stance -> offset)
	std::unordered_map<SpecificWeaponStanceKey, WeaponOffset, SpecificWeaponStanceKeyHash> specificWeaponOffsets;
	
	// Custom keyword-based weapon type offsets (customTypeName + stance -> offset)
	std::unordered_map<CustomWeaponTypeOffsetKey, WeaponOffset, CustomWeaponTypeOffsetKeyHash> customWeaponTypeOffsets;
	
	// Custom weapon mappings (sorted by keyword count for priority - most specific first)
	std::vector<CustomWeaponMapping> customWeaponMappings;
	
	// Default/empty offset for returns
	WeaponOffset emptyOffset;
	
	// Track unsaved changes
	bool isDirty{ false };
	
	// Find node in skeleton
	RE::NiNode* FindNode(RE::NiNode* a_root, const char* a_name);
	
	// Get first-person skeleton root
	RE::NiNode* GetFirstPersonNode();
	
	// Get cached spine node (avoids per-frame lookups)
	RE::NiNode* GetCachedSpineNode();
	
	// Cached node pointers (performance optimization - avoids per-frame lookups)
	RE::NiNode* cachedFPNode{ nullptr };       // Cached first-person root node
	RE::NiNode* cachedSpineNode{ nullptr };    // Cached spine node for offset application
	
	// Cached custom weapon type lookup (avoids per-frame keyword matching)
	// Mutable because GetEquippedWeaponInfo is const but updates the cache
	mutable RE::FormID cachedWeaponFormID{ 0 };        // FormID of last checked weapon
	mutable std::string cachedCustomTypeName;          // Cached custom type name for that weapon
	mutable std::string cachedEditorID;                // Cached EditorID (avoids format() allocation)
	
	// Convert euler angles to rotation matrix
	RE::NiMatrix3 EulerToMatrix(float a_x, float a_y, float a_z);
	
	// Ensure preset folder exists
	void EnsurePresetFolderExists();
	
	// Mutex for thread safety
	mutable std::shared_mutex offsetMutex;
	
	// Action blend phases
	enum class ActionPhase : uint8_t {
		Normal,        // Not in action, offsets fully applied
		BlendingOut,   // Action started, blending toward min intensity
		AtMin,         // At minimum intensity, waiting
		BlendingBack   // Blending back toward full offsets (even if still in action)
	};
	
	// Action type for per-action blend settings
	enum class ActiveActionType : uint8_t {
		None = 0,
		Attack,
		Block,
		ShieldBash,
		Bow,
		Magic,
		Sprint,
		Recoil,   // Precision mod recoil
		GPMA      // Offset Movement Animation (interact animations)
	};
	
	// Action blending state (combat actions)
	float actionBlendFactor{ 1.0f };     // 1 = full intensity, 0 = minimum
	float actionBlendProgress{ 0.0f };   // Raw 0-1 progress for curve application
	ActionPhase actionPhase{ ActionPhase::Normal };
	float timeAtMinIntensity{ 0.0f };    // How long we've been at min intensity
	float actionStartTime{ 0.0f };       // When current action started (game time)
	float currentAnimDuration{ 0.0f };   // Duration of current animation (if detected)
	float currentAnimElapsed{ 0.0f };    // Time elapsed in current animation
	bool hasAnimTiming{ false };         // Whether we have valid animation timing info
	bool inAction{ false };
	bool wasInAction{ false };
	ActiveActionType currentActionType{ ActiveActionType::None };  // Which action is currently active
	ActiveActionType lastActiveActionType{ ActiveActionType::Attack };  // Last non-None action for blend-back
	
	// Get animation timing from behavior graph
	bool GetCurrentAnimationTiming(RE::Actor* a_actor, float& a_duration, float& a_elapsed);
	
	// Animation blending state (scripted/idle animations)
	float animationBlendFactor{ 1.0f };
	float animationBlendProgress{ 0.0f };
	bool inAnimation{ false };
	bool wasInAnimation{ false };
	
	// Equip/holster blending state (weapon draw/sheath)
	float equipBlendFactor{ 0.0f };      // 0 = weapon sheathed (no offset), 1 = weapon drawn (full offset)
	float equipBlendProgress{ 0.0f };
	bool weaponDrawn{ false };
	bool wasWeaponDrawn{ false };
	
	// Event-based equip/holster tracking
	bool drawEventActive{ false };           // BeginWeaponDraw received
	bool drawCompleteReceived{ false };      // WeaponDraw received (draw complete)
	bool sheatheEventActive{ false };        // WeaponSheathe received
	bool pitchOverrideReceived{ false };     // pitchOverrideStart received
	bool unequipOutReceived{ false };        // Unequip_Out received
	
	// Sneak blending state (transition between normal and sneak offsets)
	float sneakBlendFactor{ 0.0f };          // 0 = not sneaking, 1 = sneaking
	float sneakBlendProgress{ 0.0f };        // Raw progress for blend curve
	bool isSneaking{ false };
	bool wasSneaking{ false };
	
	// Jump blending state (transition to jump offsets while jumping/falling)
	float jumpBlendFactor{ 0.0f };           // 0 = not jumping, 1 = jumping
	float jumpBlendProgress{ 0.0f };         // Raw progress for blend curve
	bool isJumping{ false };
	bool wasJumping{ false };
	
	// Sprint blending state (transition to sprint offset while sprinting)
	// Uses StartAnimatedCameraDelta/EndAnimatedCameraDelta events with IsSprinting() as fallback
	float sprintBlendFactor{ 0.0f };         // 0 = not sprinting, 1 = sprinting
	float sprintBlendProgress{ 0.0f };       // Raw progress for blend curve
	bool isSprintingForOffset{ false };      // True when sprint offset should be active
	bool wasSprintingForOffset{ false };
	bool hasSprintOffsetConfigured{ false }; // True if a sprint offset variant is configured for current weapon
	                                         // When true, sprint is NOT treated as an action (sprintBlendFactor handles it)
	bool sprintOffsetEventActive{ false };   // Set by StartAnimatedCameraDelta, cleared by EndAnimatedCameraDelta
	bool startAnimatedCameraDeltaReceived{ false }; // Whether StartAnimatedCameraDelta was received (sprint start)
	
	// Stance blending state (transition between stance offsets)
	float stanceBlendFactor{ 1.0f };         // 0 = previous stance offset, 1 = current stance offset
	float stanceBlendProgress{ 1.0f };       // Raw progress for blend curve
	Stance currentStance{ Stance::Neutral };
	Stance previousStance{ Stance::Neutral };
	
	// Captured offset values from previous stance (used as blend source)
	float stanceFromPosX{ 0.0f }, stanceFromPosY{ 0.0f }, stanceFromPosZ{ 0.0f };
	float stanceFromRotX{ 0.0f }, stanceFromRotY{ 0.0f }, stanceFromRotZ{ 0.0f };
	float stanceFromScale{ 1.0f };
	
	// Update stance blend factor
	void UpdateStanceBlend(const BlendSettings& a_blend, float a_delta);
	
	// Cached transform for pause stability (prevents arm disappearing on console open)
	struct CachedTransform {
		float posX{ 0.0f }, posY{ 0.0f }, posZ{ 0.0f };
		float rotX{ 0.0f }, rotY{ 0.0f }, rotZ{ 0.0f };
		float scale{ 1.0f };
		float combinedBlend{ 0.0f };
		bool valid{ false };
	};
	CachedTransform lastAppliedTransform;
	
	// Apply cached transform directly to skeleton (for pause stability)
	void ApplyCachedTransform();
	
	// Apply transform with selective propagation (preserves spell/particle effects)
	// This is frame-gen safe and spell-safe
	void ApplyTransformWithSelectivePropagation(RE::NiNode* a_targetNode, RE::NiNode* a_fpNode);
	
	// Check if player is in an action that should blend out offsets
	bool IsPlayerInAction(RE::PlayerCharacter* a_player, const BlendSettings& a_blend);
	
	// Get the specific action type the player is in
	ActiveActionType GetActiveActionType(RE::PlayerCharacter* a_player, const BlendSettings& a_blend);
	
	// Get the ActionBlendConfig for the current action type
	const ActionBlendConfig& GetActionConfig(const BlendSettings& a_blend, ActiveActionType a_type) const;
	
	// Check if player is in a scripted/idle animation
	bool IsPlayerInAnimation(RE::PlayerCharacter* a_player, const BlendSettings& a_blend);
	
	// Update blend factors based on action/animation state
	void UpdateActionBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateAnimationBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateEquipBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateSneakBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateJumpBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateSprintBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta);
	void UpdateGPMABlend(const BlendSettings& a_blend, float a_delta);  // GPMA interact animation blending
	
	// Stances NG magic effects (detected at runtime after save load)
	// FormIDs from StancesNG.esp: Bear=0x803 (Low), Wolf=0x805 (Mid), Hawk=0x806 (High)
	RE::EffectSetting* stanceHighEffect{ nullptr };   // Hawk Stance (0x806)
	RE::EffectSetting* stanceMidEffect{ nullptr };    // Wolf Stance (0x805)
	RE::EffectSetting* stanceLowEffect{ nullptr };    // Bear Stance (0x803)
	
	// Dynamic Weapon Movesets perks (detected at runtime after save load)
	// FormIDs from "Stances - Dynamic Weapon Movesets SE.esp"
	RE::BGSPerk* dwmHighPerk{ nullptr };   // High stance perk (0x42518)
	RE::BGSPerk* dwmMidPerk{ nullptr };    // Mid stance perk (0x42519)
	RE::BGSPerk* dwmLowPerk{ nullptr };    // Low stance perk (0x4251A)
	
	bool stancesInitialized{ false };
	bool saveLoaded{ false };  // Only initialize stances after a save is loaded
	bool cancelAttackSKSEInstalled{ false };  // Whether CancelAttackSKSE plugin is installed
	
	// Initialize Stances NG integration (call after save load)
	void InitStancesNG();
	
	// Detect if CancelAttackSKSE plugin is installed
	bool IsCancelAttackSKSEInstalled() const;
	
	// Baseline transform struct for absolute positioning (prevents accumulation during pause)
	struct BaselineTransform
	{
		RE::NiPoint3 translate{};
		RE::NiMatrix3 rotate{};
		float scale{1.0f};
		bool captured{false};
	};
	
	BaselineTransform baselineTransform{};
	bool skipBaselineCapture{false};  // Set to true when SKSE Menu Framework is open for live adjustments
	
	// Capture or reset the baseline transform
	void CaptureBaselineTransform(RE::NiNode* a_targetNode);
	void InvalidateBaselineTransform();
	
	// Animation event tracking
	AnimEventType lastAnimEvent{ AnimEventType::None };
	float lastAnimEventTime{ 0.0f };
	float currentGameTime{ 0.0f };
	bool animEventsRegistered{ false };
	bool inputEventsRegistered{ false };
	
	// Health check: detect silent sink invalidation and force re-registration.
	// The engine can rebuild the animation graph (cell transitions, mod interactions, etc.)
	// which silently removes our event sink without notifying us.
	float lastAnimEventReceivedTime{ 0.0f };     // Game time of last received event
	float timeSinceLastEventCheck{ 0.0f };        // Accumulator for health check interval
	static constexpr float ANIM_EVENT_HEALTH_CHECK_INTERVAL = 5.0f;  // Check every 5 seconds
	static constexpr float ANIM_EVENT_STALE_THRESHOLD = 10.0f;       // No events for 10s = stale
	void ForceReRegisterAnimationEvents();
	
	// Recent events buffer for overlay display
	std::deque<RecentAnimEvent> recentEvents;
	
	// Specific event tracking for precise action detection
	bool attackEventActive{ false };      // Between weaponSwing and attackStop
	bool blockEventActive{ false };       // Between blockStartOut and blockStop
	bool bashEventActive{ false };        // Between bashAttack and bashStop (shield bash)
	bool bowDrawEventActive{ false };     // Between bowDraw and bowEnd/bowReset
	bool castEventActive{ false };        // Between BeginCast* and CastStop
	bool sprintEventActive{ false };      // Between tailSprint and SprintStop
	bool recoilEventActive{ false };      // Between recoilStart and attackStop (Precision mod)
	
	// GPMA (Offset Movement Animation) state tracking
	// Polls bOffsetGPMA animation variable after activate key is pressed
	// When bOffsetGPMA becomes true, blend out ALL offsets until it becomes false
	bool gpmaActive{ false };             // True when bOffsetGPMA variable is true
	bool gpmaBlendingBack{ false };       // True when blending back in after GPMA ends
	float gpmaBlendFactor{ 0.0f };        // 0 = full offset, 1 = no offset (blended out for GPMA)
	float gpmaBlendProgress{ 0.0f };
	bool gpmaPolling{ false };            // True when polling bOffsetGPMA after activate press
	float gpmaPollTimer{ 0.0f };          // Timer for polling window
	static constexpr float GPMA_POLL_WINDOW = 1.0f;   // Poll for bOffsetGPMA for 1s after activate
	static constexpr float GPMA_POLL_INTERVAL = 0.05f; // Poll every 50ms
	
	// Paraglider blend state (Loki's Skyrim Paraglider mod)
	// Detection: polls "bParaGliding" behavior graph bool variable, which is set by the
	// paraglider behavior graph state machine when the player is actively paragliding.
	bool paraglideActive{ false };         // True when paragliding
	bool paraglideBlendingBack{ false };   // True when blending back in after landing
	float paraglideBlendFactor{ 0.0f };    // 0 = full offset, 1 = blended out
	float paraglideBlendProgress{ 0.0f };
	bool paraglideModDetected{ false };    // Whether "bParaGliding" graph variable exists
	bool paraglideModChecked{ false };     // One-time check per save load
	void UpdateParaglideBlend(const BlendSettings& a_blend, float a_delta);
	
	// Weapon inspect blend state (1st Person Weapon Check mod)
	// Tracks TESGlobal from Weapon Check.esp (formID 0x801): 1 = inspecting, 0 = not
	RE::TESGlobal* weaponInspectGlobal{ nullptr };
	bool weaponInspectLoaded{ false };     // Whether we attempted to load the global
	bool weaponInspectActive{ false };     // True when weapon inspect animation is playing
	bool weaponInspectBlendingBack{ false };
	float weaponInspectBlendFactor{ 0.0f };
	float weaponInspectBlendProgress{ 0.0f };
	void UpdateWeaponInspectBlend(const BlendSettings& a_blend, float a_delta);
	void LoadWeaponInspectGlobal();
	
	float attackEventStartTime{ 0.0f };   // When current attack started
	float attackEventDuration{ 0.0f };    // Estimated attack duration
	
	// Animation timing overlay data
	AnimTimingInfo currentAnimTiming;  // Current animation timing for overlay
	
	// Blend-back timing
	bool blendBackTriggered{ false };     // Whether we should start blending back
	float blendBackTriggerTime{ 0.0f };   // When blend-back was triggered (for delay)
	
	// Per-action event flags for blend-back triggers
	bool attackWinStartReceived{ false }; // Whether AttackWinStart was received this attack
	bool attackWinEndReceived{ false };   // Whether AttackWinEnd was received this attack
	bool powerAttackEndingSoonReceived{ false }; // SBF_PowerAttackEndingSoon (State Behavior Framework)
	bool currentAttackIsPowerAttack{ false }; // Whether current attack is a power attack
	bool attackInitiated{ false };        // Whether SBF_NormalAttackStart was received (attack initiated before swing)
	bool cancelSequenceActive{ false };   // Whether we're in a cancel sequence (InterruptCast while in action)
	bool interruptCastReceived{ false };  // Whether InterruptCast was received
	bool bowReleaseReceived{ false };     // Whether BowRelease/ArrowRelease was received
	bool spellFireReceived{ false };      // Whether SpellFire was received
	bool blockStopReceived{ false };      // Whether BlockStop was received
	bool blockAttackStopReceived{ false }; // Whether AttackStop was received while blocking (parry)
	bool bashStopReceived{ false };       // Whether BashStop was received (shield bash end)
	bool sprintStopReceived{ false };     // Whether SprintStop was received
	bool endAnimatedCameraDeltaReceived{ false }; // Whether EndAnimatedCameraDelta was received (sprint end)
	bool recoilAttackStopReceived{ false }; // Whether AttackStop was received during recoil (Precision mod)
	
	// Cooldown after Stop events to prevent fallback detection from re-triggering
	float blockStopCooldown{ 0.0f };      // Time remaining after BlockStop to ignore IsBlocking
	float sprintStopCooldown{ 0.0f };     // Time remaining after SprintStop to ignore IsSprinting
	static constexpr float STOP_EVENT_COOLDOWN = 0.3f;  // How long to ignore fallbacks after Stop events
	
	// Parse animation event name to type
	AnimEventType ParseAnimEvent(const RE::BSFixedString& a_tag) const;
	
	// Handle specific animation events
	void OnAnimEvent(AnimEventType a_type);
};

