#include "WeaponAdjust.h"

namespace
{
	constexpr float PI = 3.14159265358979323846f;
	constexpr float DEG_TO_RAD = PI / 180.0f;
	
	// All weapon types with their internal and display names
	const std::vector<WeaponTypeInfo> g_weaponTypes = {
		{ RE::WEAPON_TYPE::kHandToHandMelee, "Unarmed", "Unarmed" },
		{ RE::WEAPON_TYPE::kOneHandSword, "OneHandSword", "One-Handed Sword" },
		{ RE::WEAPON_TYPE::kOneHandDagger, "OneHandDagger", "Dagger" },
		{ RE::WEAPON_TYPE::kOneHandAxe, "OneHandAxe", "One-Handed Axe" },
		{ RE::WEAPON_TYPE::kOneHandMace, "OneHandMace", "Mace" },
		{ RE::WEAPON_TYPE::kTwoHandSword, "TwoHandSword", "Two-Handed Sword" },
		{ RE::WEAPON_TYPE::kTwoHandAxe, "TwoHandAxe", "Two-Handed Axe/Hammer" },
		{ RE::WEAPON_TYPE::kBow, "Bow", "Bow" },
		{ RE::WEAPON_TYPE::kStaff, "Staff", "Staff" },
		{ RE::WEAPON_TYPE::kCrossbow, "Crossbow", "Crossbow" }
	};
}

const std::vector<WeaponTypeInfo>& WeaponAdjustManager::GetAllWeaponTypes()
{
	return g_weaponTypes;
}

// Animation event name lookup table
namespace AnimEvents
{
	struct EventMapping
	{
		const char* name;
		AnimEventType type;
	};
	
	// Sorted by frequency of occurrence for faster lookup
	static constexpr EventMapping g_eventMappings[] = {
		// Most common combat events first
		{ "attackStop", AnimEventType::AttackStop },
		{ "weaponSwing", AnimEventType::WeaponSwing },
		{ "weaponLeftSwing", AnimEventType::WeaponLeftSwing },
		{ "HitFrame", AnimEventType::HitFrame },
		{ "preHitFrame", AnimEventType::PreHitFrame },
		{ "AttackWinStart", AnimEventType::AttackWinStart },
		{ "AttackWinStartLeft", AnimEventType::AttackWinStartLeft },
		{ "AttackWinEnd", AnimEventType::AttackWinEnd },
		{ "AttackWinEndLeft", AnimEventType::AttackWinEndLeft },
		{ "PowerAttackStop", AnimEventType::PowerAttackStop },
		
		// Power attack start events (various directions)
		{ "attackStart", AnimEventType::AttackStart },
		{ "attackStartLeft", AnimEventType::AttackStartLeft },
		{ "attackPowerStartInPlace", AnimEventType::AttackPowerStart },
		{ "attackPowerStartBackward", AnimEventType::AttackPowerStart },
		{ "attackPowerStartLeft", AnimEventType::AttackPowerStart },
		{ "attackPowerStartRight", AnimEventType::AttackPowerStart },
		{ "attackPowerStartForward", AnimEventType::AttackPowerStart },
		{ "attackPowerStartDualWield", AnimEventType::AttackPowerStart },
		{ "attackPowerStart_2HWSprint", AnimEventType::AttackPowerStart },
		{ "attackPowerStart_2HMSprint", AnimEventType::AttackPowerStart },
		
		// State Behavior Framework events
		{ "SBF_PowerAttackEndingSoon", AnimEventType::SBF_PowerAttackEndingSoon },
		
		// Block events
		{ "blockStartOut", AnimEventType::BlockStart },
		{ "blockStop", AnimEventType::BlockStop },
		{ "bashAttack", AnimEventType::BashAttack },
		{ "SBF_BashStart", AnimEventType::SBF_BashStart },
		{ "bashStop", AnimEventType::BashStop },
		{ "bashExit", AnimEventType::BashExit },
		
		// Recoil events (Precision mod)
		{ "recoilStart", AnimEventType::RecoilStart },
		{ "recoilLargeStart", AnimEventType::RecoilLargeStart },
		{ "Collision_Recoil", AnimEventType::CollisionRecoil },
		{ "Collision_RecoilStop", AnimEventType::CollisionRecoilStop },
		
		// Bow events
		{ "bowDraw", AnimEventType::BowDraw },
		{ "bowDrawStart", AnimEventType::BowDrawStart },
		{ "BowDrawn", AnimEventType::BowDrawn },
		{ "BowRelease", AnimEventType::BowRelease },
		{ "arrowRelease", AnimEventType::ArrowRelease },
		{ "bowEnd", AnimEventType::BowEnd },
		{ "bowReset", AnimEventType::BowReset },
		{ "arrowAttach", AnimEventType::ArrowAttach },
		{ "arrowDetach", AnimEventType::ArrowDetach },
		
		// Magic events
		{ "BeginCastRight", AnimEventType::BeginCastRight },
		{ "BeginCastLeft", AnimEventType::BeginCastLeft },
		{ "BeginCastVoice", AnimEventType::BeginCastVoice },
		{ "MRh_SpellFire_Event", AnimEventType::SpellFire },
		{ "MLh_SpellFire_Event", AnimEventType::SpellFire },
		{ "CastStop", AnimEventType::CastStop },
		
		// Weapon equip events
		{ "weaponDraw", AnimEventType::WeaponDraw },
		{ "BeginWeaponDraw", AnimEventType::BeginWeaponDraw },
		{ "weaponSheathe", AnimEventType::WeaponSheathe },
		{ "BeginWeaponSheathe", AnimEventType::WeaponSheathe },
		{ "pitchOverrideStart", AnimEventType::PitchOverrideStart },
		{ "Unequip_Out", AnimEventType::UnequipOut },
		{ "unequip_out", AnimEventType::UnequipOut },
		
		// Movement events
		{ "tailSprint", AnimEventType::SprintStart },
		{ "SprintStop", AnimEventType::SprintStop },
		{ "EndAnimatedCameraDelta", AnimEventType::EndAnimatedCameraDelta },
		{ "JumpUp", AnimEventType::JumpUp },
		{ "JumpFall", AnimEventType::JumpFall },
		{ "JumpDown", AnimEventType::JumpDown },
		
		// Combat state transitions
		{ "tailCombatIdle", AnimEventType::TailCombatIdle },
		{ "tailCombatState", AnimEventType::TailCombatState },
		{ "SBF_ReadyStart", AnimEventType::SBF_ReadyStart },
		
		// GPMA (Offset Movement Animation) events
		{ "OffsetGPMA", AnimEventType::OffsetGPMA },
		{ "OffsetGPMAStop", AnimEventType::OffsetGPMAStop },
	};
	
	static constexpr size_t g_numMappings = sizeof(g_eventMappings) / sizeof(g_eventMappings[0]);
	
	// Hash map for O(1) event lookup (built once on first use)
	inline const std::unordered_map<std::string_view, AnimEventType>& GetEventMap()
	{
		static const std::unordered_map<std::string_view, AnimEventType> eventMap = []() {
			std::unordered_map<std::string_view, AnimEventType> map;
			map.reserve(g_numMappings);
			for (size_t i = 0; i < g_numMappings; ++i) {
				map.emplace(g_eventMappings[i].name, g_eventMappings[i].type);
			}
			return map;
		}();
		return eventMap;
	}
}

AnimEventType WeaponAdjustManager::ParseAnimEvent(const RE::BSFixedString& a_tag) const
{
	if (!a_tag.data() || a_tag.empty()) {
		return AnimEventType::None;
	}
	
	// O(1) hash map lookup instead of linear search
	const auto& eventMap = AnimEvents::GetEventMap();
	auto it = eventMap.find(a_tag.c_str());
	if (it != eventMap.end()) {
		return it->second;
	}
	
	return AnimEventType::None;
}

const char* WeaponAdjustManager::GetAnimEventName(AnimEventType a_type) const
{
	for (size_t i = 0; i < AnimEvents::g_numMappings; ++i) {
		if (AnimEvents::g_eventMappings[i].type == a_type) {
			return AnimEvents::g_eventMappings[i].name;
		}
	}
	return "None";
}

float WeaponAdjustManager::GetTimeSinceLastEvent() const
{
	return currentGameTime - lastAnimEventTime;
}

void WeaponAdjustManager::OnAnimEvent(AnimEventType a_type)
{
	auto* settings = Settings::GetSingleton();
	
	lastAnimEvent = a_type;
	lastAnimEventTime = currentGameTime;
	
	if (settings->debugLogging) {
		logger::info("AnimEvent: {}", GetAnimEventName(a_type));
	}
	
	switch (a_type) {
	// Attack events - all these start an attack and should trigger blend-out
	case AnimEventType::WeaponSwing:
	case AnimEventType::WeaponLeftSwing:
	case AnimEventType::AttackStart:
	case AnimEventType::AttackStartLeft:
		attackEventActive = true;
		attackEventStartTime = currentGameTime;
		attackWinStartReceived = false;  // Reset for new attack
		attackWinEndReceived = false;
		powerAttackEndingSoonReceived = false;
		currentAttackIsPowerAttack = false;  // Regular attack
		blendBackTriggered = false;
		recoilEventActive = false;  // Clear recoil state for new attack
		recoilAttackStopReceived = false;
		attackEventDuration = 0.6f;  // Default estimate
		break;
		
	case AnimEventType::AttackPowerStart:
		attackEventActive = true;
		attackEventStartTime = currentGameTime;
		attackWinStartReceived = false;  // Reset for new attack
		attackWinEndReceived = false;
		powerAttackEndingSoonReceived = false;
		currentAttackIsPowerAttack = true;  // Power attack - will use SBF event
		recoilEventActive = false;  // Clear recoil state for new attack
		recoilAttackStopReceived = false;
		blendBackTriggered = false;
		attackEventDuration = 1.0f;  // Power attacks are longer
		if (settings->debugLogging) {
			logger::info("Power attack started - will use SBF_PowerAttackEndingSoon for blend-back");
		}
		break;
		
	case AnimEventType::AttackWinStart:
	case AnimEventType::AttackWinStartLeft:
		// AttackWinStart/Left signals the attack has connected/hit
		attackWinStartReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("{} received - may trigger blend-back", 
				a_type == AnimEventType::AttackWinStart ? "AttackWinStart" : "AttackWinStartLeft");
		}
		break;
		
	case AnimEventType::AttackWinEnd:
	case AnimEventType::AttackWinEndLeft:
		// AttackWinEnd/Left signals the attack recovery window is ending
		attackWinEndReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("{} received - may trigger blend-back",
				a_type == AnimEventType::AttackWinEnd ? "AttackWinEnd" : "AttackWinEndLeft");
		}
		break;
		
	case AnimEventType::SBF_PowerAttackEndingSoon:
		// State Behavior Framework event - fires ~0.5s before power attack ends
		// Only for power attacks - provides early blend-back trigger
		powerAttackEndingSoonReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("SBF_PowerAttackEndingSoon received - power attack blend-back triggered");
		}
		break;
		
	case AnimEventType::AttackStop:
	case AnimEventType::PowerAttackStop:
		{
			bool wasInAttack = attackEventActive;
			attackEventActive = false;
			
			// Check if this is a RECOIL: attackStop fired BEFORE we received the expected trigger event
			// Recoil occurs when attack is interrupted (hitting shield, wall, etc.)
			bool isRecoil = wasInAttack && !attackWinStartReceived && !attackWinEndReceived && !powerAttackEndingSoonReceived;
			
			if (isRecoil) {
				// Early attackStop = recoil - trigger blend-back immediately with recoil settings
				recoilEventActive = true;  // Mark as recoil for action config selection
				recoilAttackStopReceived = true;  // Trigger blend-back
				blendBackTriggerTime = currentGameTime;
				if (settings->debugLogging) {
					logger::info("RECOIL detected: attackStop fired before trigger event - immediate blend-back");
				}
			} else {
				// Normal attack end - blend-back if no trigger was received
				if (!attackWinStartReceived && !attackWinEndReceived && !powerAttackEndingSoonReceived) {
					blendBackTriggerTime = currentGameTime;
				}
			}
			
			// AttackStop can also fire during blocking (parry/timed block)
			// Must set blendBackTriggered = true so SBF_ReadyStart doesn't undo this
			if (blockEventActive) {
				blockAttackStopReceived = true;
				blendBackTriggered = true;  // Immediate blend-back, survives state clears
				blendBackTriggerTime = currentGameTime;
				if (settings->debugLogging) {
					logger::info("AttackStop during block - parry/timed block, immediate blend-back");
				}
			}
		}
		break;
		
	case AnimEventType::BashAttack:
	case AnimEventType::SBF_BashStart:
		// Shield bash started - this is a separate action from regular blocking
		// Both bashAttack and SBF_BashStart indicate a shield bash
		bashEventActive = true;
		bashStopReceived = false;
		blendBackTriggered = false;
		if (settings->debugLogging) {
			logger::info("{} received - shield bash action started", 
				a_type == AnimEventType::SBF_BashStart ? "SBF_BashStart" : "BashAttack");
		}
		break;
		
	case AnimEventType::BashStop:
	case AnimEventType::BashExit:
		// BashStop or bashExit signals end of shield bash
		bashEventActive = false;
		bashStopReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("{} received - shield bash blend-back triggered",
				a_type == AnimEventType::BashExit ? "bashExit" : "bashStop");
		}
		break;
		
	// Recoil events (Precision mod) - optional, early attackStop detection is primary
	case AnimEventType::RecoilStart:
	case AnimEventType::RecoilLargeStart:
	case AnimEventType::CollisionRecoil:
		// Recoil started via Precision event - trigger recoil action with immediate blend-back
		recoilEventActive = true;
		recoilAttackStopReceived = true;  // Trigger blend-back immediately
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			const char* eventName = a_type == AnimEventType::RecoilStart ? "recoilStart" :
			                        (a_type == AnimEventType::RecoilLargeStart ? "recoilLargeStart" : "Collision_Recoil");
			logger::info("{} received - Precision recoil, immediate blend-back", eventName);
		}
		break;
		
	case AnimEventType::CollisionRecoilStop:
		// Recoil cancelled by player movement - clear recoil state
		recoilEventActive = false;
		if (settings->debugLogging) {
			logger::info("Collision_RecoilStop received - recoil state cleared");
		}
		break;
		
	// Block events
	case AnimEventType::BlockStart:
		blockEventActive = true;
		blockStopReceived = false;
		blockAttackStopReceived = false;  // Reset parry flag for new block
		bashStopReceived = false;  // Reset for new block
		blockStopCooldown = 0.0f;  // Reset cooldown when starting new block
		break;
		
	case AnimEventType::BlockStop:
		blockEventActive = false;
		blockStopReceived = true;
		blockStopCooldown = STOP_EVENT_COOLDOWN;  // Prevent fallback from re-triggering
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("BlockStop received - blend-back triggered, cooldown started");
		}
		break;
		
	// Bow events
	case AnimEventType::BowDraw:
	case AnimEventType::BowDrawStart:
		bowDrawEventActive = true;
		bowReleaseReceived = false;
		attackEventStartTime = currentGameTime;
		break;
		
	case AnimEventType::BowRelease:
	case AnimEventType::ArrowRelease:
		bowReleaseReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("BowRelease received - may trigger blend-back");
		}
		break;
		
	case AnimEventType::BowEnd:
	case AnimEventType::BowReset:
		bowDrawEventActive = false;
		break;
		
	// Magic events
	case AnimEventType::BeginCastRight:
	case AnimEventType::BeginCastLeft:
	case AnimEventType::BeginCastVoice:
		castEventActive = true;
		spellFireReceived = false;
		attackEventStartTime = currentGameTime;
		break;
		
	case AnimEventType::SpellFire:
		spellFireReceived = true;
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("SpellFire received - may trigger blend-back");
		}
		break;
		
	case AnimEventType::CastStop:
		castEventActive = false;
		break;
		
	// Sprint events
	case AnimEventType::SprintStart:
		sprintEventActive = true;
		sprintStopReceived = false;
		endAnimatedCameraDeltaReceived = false;  // Reset for new sprint
		sprintStopCooldown = 0.0f;  // Reset cooldown when starting new sprint
		break;
		
	case AnimEventType::SprintStop:
		sprintEventActive = false;
		sprintStopReceived = true;
		sprintStopCooldown = STOP_EVENT_COOLDOWN;  // Prevent fallback from re-triggering
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("SprintStop received - blend-back triggered, cooldown started");
		}
		break;
		
	case AnimEventType::EndAnimatedCameraDelta:
		// Primary sprint end trigger - fires when camera returns to normal after sprint
		endAnimatedCameraDeltaReceived = true;
		sprintEventActive = false;
		sprintStopCooldown = STOP_EVENT_COOLDOWN;  // Prevent fallback from re-triggering
		blendBackTriggerTime = currentGameTime;
		if (settings->debugLogging) {
			logger::info("EndAnimatedCameraDelta received - sprint blend-back triggered");
		}
		break;
		
	// Weapon draw/sheathe events (for event-based equip detection)
	case AnimEventType::BeginWeaponDraw:
		drawEventActive = true;
		drawCompleteReceived = false;
		// Clear holster flags when starting draw
		sheatheEventActive = false;
		pitchOverrideReceived = false;
		unequipOutReceived = false;
		if (settings->debugLogging) {
			logger::info("BeginWeaponDraw received - draw animation starting");
		}
		break;
		
	case AnimEventType::WeaponDraw:
		drawEventActive = false;
		drawCompleteReceived = true;
		if (settings->debugLogging) {
			logger::info("WeaponDraw received - draw animation complete");
		}
		break;
		
	case AnimEventType::PitchOverrideStart:
		pitchOverrideReceived = true;
		// Clear draw flags when starting sheathe
		drawEventActive = false;
		drawCompleteReceived = false;
		if (settings->debugLogging) {
			logger::info("PitchOverrideStart received - early sheathe event");
		}
		break;
		
	case AnimEventType::WeaponSheathe:
		sheatheEventActive = true;
		// Clear draw flags
		drawEventActive = false;
		drawCompleteReceived = false;
		if (settings->debugLogging) {
			logger::info("WeaponSheathe received - sheathe animation");
		}
		break;
		
	case AnimEventType::UnequipOut:
		unequipOutReceived = true;
		if (settings->debugLogging) {
			logger::info("Unequip_Out received - unequip event");
		}
		break;
		
	// Combat idle often signals end of various actions
	case AnimEventType::TailCombatIdle:
		// This often fires after actions end - can be used as fallback
		// Don't reset active states here as specific stop events are more reliable
		break;
		
	// SBF_ReadyStart - player returned to ready/idle state, clear action ACTIVE flags
	// BUT preserve "Received" flags - they indicate blend-back triggers that need to complete
	case AnimEventType::SBF_ReadyStart:
		if (settings->debugLogging) {
			logger::info("SBF_ReadyStart received - clearing active action states (preserving triggers)");
		}
		// Clear action ACTIVE flags (action is no longer happening)
		attackEventActive = false;
		currentAttackIsPowerAttack = false;
		recoilEventActive = false;
		blockEventActive = false;
		bashEventActive = false;
		bowDrawEventActive = false;
		castEventActive = false;
		sprintEventActive = false;
		
		// GPMA: When we return to ready state, trigger blend-back if GPMA was active
		// This is a fallback - bOffsetGPMA polling also triggers blend-back
		if (gpmaActive) {
			gpmaActive = false;
			gpmaBlendingBack = true;
			if (settings->debugLogging) {
				logger::info("GPMA: SBF_ReadyStart triggered blend-back");
			}
		}
		
		// DO NOT clear "Received" trigger flags here!
		// These indicate blend-back was triggered and should persist until:
		// 1. A new action starts (cleared in UpdateActionBlend)
		// 2. Blend-back completes
		// Flags preserved: attackWinStartReceived, attackWinEndReceived, powerAttackEndingSoonReceived,
		//                  recoilAttackStopReceived, blockStopReceived, blockAttackStopReceived,
		//                  bashStopReceived, bowReleaseReceived, spellFireReceived, sprintStopReceived
		break;
	
	// GPMA (Offset Movement Animation) events - logged for debugging
	// Actual GPMA detection uses bOffsetGPMA variable polling
	case AnimEventType::OffsetGPMA:
		if (settings->debugLogging) {
			logger::info("GPMA: OffsetGPMA event received (polling={}, active={}, blendingBack={})", 
				gpmaPolling, gpmaActive, gpmaBlendingBack);
		}
		break;
		
	case AnimEventType::OffsetGPMAStop:
		if (settings->debugLogging) {
			logger::info("GPMA: OffsetGPMAStop event received");
		}
		break;
		
	default:
		break;
	}
}

RE::BSEventNotifyControl WeaponAdjustManager::ProcessEvent(const RE::BSAnimationGraphEvent* a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>*)
{
	if (!a_event) {
		return RE::BSEventNotifyControl::kContinue;
	}
	
	auto* settings = Settings::GetSingleton();
	
	// Store event for overlay display (regardless of debug logging)
	if (settings->showAnimEventOverlay && a_event->tag.data() && !a_event->tag.empty()) {
		RecentAnimEvent evt;
		evt.name = a_event->tag.c_str();
		evt.timestamp = currentGameTime;
		
		// Add to front and limit size
		recentEvents.insert(recentEvents.begin(), evt);
		if (recentEvents.size() > MAX_OVERLAY_EVENTS) {
			recentEvents.pop_back();
		}
	}
	
	// Log ALL animation events when debug logging is enabled
	if (settings->debugLogging && a_event->tag.data() && !a_event->tag.empty()) {
		logger::info("AnimEvent received: '{}'", a_event->tag.c_str());
	}
	
	AnimEventType eventType = ParseAnimEvent(a_event->tag);
	if (eventType != AnimEventType::None) {
		OnAnimEvent(eventType);
	}
	
	return RE::BSEventNotifyControl::kContinue;
}

RE::BSEventNotifyControl WeaponAdjustManager::ProcessEvent(RE::InputEvent* const* a_event, RE::BSTEventSource<RE::InputEvent*>*)
{
	if (!a_event) {
		return RE::BSEventNotifyControl::kContinue;
	}
	
	// Look for the activate button being pressed
	for (auto* event = *a_event; event; event = event->next) {
		if (event->eventType != RE::INPUT_EVENT_TYPE::kButton) {
			continue;
		}
		
		auto* buttonEvent = static_cast<RE::ButtonEvent*>(event);
		if (!buttonEvent->IsDown()) {
			continue;
		}
		
		// Check if this is the Activate control
		auto* controlMap = RE::ControlMap::GetSingleton();
		if (!controlMap) {
			continue;
		}
		
		// Get the user event string for this button
		auto userEvent = controlMap->GetUserEventName(buttonEvent->GetIDCode(), buttonEvent->device.get(), RE::ControlMap::InputContextID::kGameplay);
		
		if (userEvent == "Activate") {
			// Activate key pressed - start polling bOffsetGPMA variable
			// Only start polling if not already in GPMA sequence
			if (!gpmaActive && !gpmaBlendingBack && !gpmaPolling) {
				gpmaPolling = true;
				gpmaPollTimer = 0.0f;
				
				auto* settings = Settings::GetSingleton();
				if (settings->debugLogging) {
					logger::info("Activate key pressed - polling bOffsetGPMA for {}s", GPMA_POLL_WINDOW);
				}
			}
		}
	}
	
	return RE::BSEventNotifyControl::kContinue;
}

void WeaponAdjustManager::RegisterAnimationEvents()
{
	if (animEventsRegistered) {
		return;
	}
	
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		logger::warn("RegisterAnimationEvents: Player not available yet");
		return;
	}
	
	// Check if player has valid 3D/animation graph
	auto* player3D = player->Get3D(false);
	if (!player3D) {
		logger::warn("RegisterAnimationEvents: Player 3D not available yet");
		return;
	}
	
	// Register as animation event sink for the player
	bool success = player->AddAnimationGraphEventSink(this);
	animEventsRegistered = true;
	
	logger::info("Registered for player animation events (success={})", success);
	
	// Register for input events (to detect activate key for GPMA event listening)
	auto* inputDeviceManager = RE::BSInputDeviceManager::GetSingleton();
	if (inputDeviceManager) {
		inputDeviceManager->AddEventSink(this);
		logger::info("Registered for input events (GPMA bOffsetGPMA variable polling)");
	}
}

const char* WeaponAdjustManager::GetWeaponTypeName(RE::WEAPON_TYPE a_type)
{
	for (const auto& info : g_weaponTypes) {
		if (info.type == a_type) {
			return info.name;
		}
	}
	return "Unknown";
}

const char* WeaponAdjustManager::GetWeaponTypeDisplayName(RE::WEAPON_TYPE a_type)
{
	for (const auto& info : g_weaponTypes) {
		if (info.type == a_type) {
			return info.displayName;
		}
	}
	return "Unknown";
}

void WeaponAdjustManager::InitStancesNG()
{
	auto* settings = Settings::GetSingleton();
	if (!settings->stancesNGInstalled || !settings->enableStanceSupport) {
		stancesInitialized = true;
		return;
	}
	
	// Only initialize after a save has been loaded
	if (!saveLoaded) {
		logger::debug("Stances NG init deferred - waiting for save load");
		return;
	}
	
	// If already initialized and effects found, don't re-init
	if (stancesInitialized && (stanceHighEffect || stanceMidEffect || stanceLowEffect)) {
		return;
	}
	
	// Look up Stances NG magic effects by FormID from StancesNG.esp
	// According to mod documentation:
	// - Bear Stance (Low): FormID 0x803
	// - Wolf Stance (Mid): FormID 0x805  
	// - Hawk Stance (High): FormID 0x806
	
	auto* dataHandler = RE::TESDataHandler::GetSingleton();
	if (!dataHandler) {
		logger::error("TESDataHandler not available for Stances NG lookup");
		return;
	}
	
	constexpr RE::FormID kBearStanceFormID = 0x803;  // High (swapped)
	constexpr RE::FormID kWolfStanceFormID = 0x805;  // Mid
	constexpr RE::FormID kHawkStanceFormID = 0x806;  // Low (swapped)
	constexpr const char* kPluginName = "StancesNG.esp";
	
	// Look up magic effects by FormID (High/Low swapped based on user testing)
	auto* highForm = dataHandler->LookupForm(kBearStanceFormID, kPluginName);  // Bear = High
	auto* midForm = dataHandler->LookupForm(kWolfStanceFormID, kPluginName);
	auto* lowForm = dataHandler->LookupForm(kHawkStanceFormID, kPluginName);   // Hawk = Low
	
	// Cast to EffectSetting (magic effect)
	if (highForm) {
		stanceHighEffect = highForm->As<RE::EffectSetting>();
	}
	if (midForm) {
		stanceMidEffect = midForm->As<RE::EffectSetting>();
	}
	if (lowForm) {
		stanceLowEffect = lowForm->As<RE::EffectSetting>();
	}
	
	stancesInitialized = true;
	
	// Log what we found (High/Low swapped based on user testing)
	logger::info("Stances NG magic effect detection (from {}):", kPluginName);
	logger::info("  Bear/High (0x{:03X}): {} (FormID: 0x{:08X})", 
		kBearStanceFormID,
		stanceHighEffect ? "Found" : "Not found",
		stanceHighEffect ? stanceHighEffect->GetFormID() : 0);
	logger::info("  Wolf/Mid (0x{:03X}): {} (FormID: 0x{:08X})", 
		kWolfStanceFormID,
		stanceMidEffect ? "Found" : "Not found",
		stanceMidEffect ? stanceMidEffect->GetFormID() : 0);
	logger::info("  Hawk/Low (0x{:03X}): {} (FormID: 0x{:08X})", 
		kHawkStanceFormID,
		stanceLowEffect ? "Found" : "Not found",
		stanceLowEffect ? stanceLowEffect->GetFormID() : 0);
	
	if (!stanceHighEffect && !stanceMidEffect && !stanceLowEffect) {
		logger::warn("Stances NG installed but no stance magic effects found");
		logger::warn("Make sure StancesNG.esp is loaded in your load order");
	}
}

bool WeaponAdjustManager::IsStancesNGAvailable() const
{
	auto* settings = Settings::GetSingleton();
	return settings->stancesNGInstalled && settings->enableStanceSupport;
}

WeaponAdjustManager::StanceDetectionInfo WeaponAdjustManager::GetStanceDetectionInfo() const
{
	StanceDetectionInfo info;
	info.initialized = stancesInitialized;
	info.highFound = stanceHighEffect != nullptr;
	info.midFound = stanceMidEffect != nullptr;
	info.lowFound = stanceLowEffect != nullptr;
	return info;
}

Stance WeaponAdjustManager::GetCurrentStance() const
{
	auto* settings = Settings::GetSingleton();
	if (!settings->stancesNGInstalled || !settings->enableStanceSupport) {
		return Stance::Neutral;
	}
	
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		return Stance::Neutral;
	}
	
	// Re-try initialization if effects weren't found (save may not have been loaded)
	if (!stanceHighEffect && !stanceMidEffect && !stanceLowEffect) {
		const_cast<WeaponAdjustManager*>(this)->InitStancesNG();
	}
	
	// Check which stance magic effect the player has active using HasMagicEffect
	auto* magicTarget = player->AsMagicTarget();
	if (!magicTarget) {
		return Stance::Neutral;
	}
	
	// Check for specific stance effects (primary method)
	// Debug: Log which effect is detected
	auto* debugSettings = Settings::GetSingleton();
	
	if (stanceHighEffect && magicTarget->HasMagicEffect(stanceHighEffect)) {
		if (debugSettings->debugLogging) {
			logger::debug("Stance detected via HighEffect (Bear 0x803): returning High");
		}
		return Stance::High;
	}
	if (stanceMidEffect && magicTarget->HasMagicEffect(stanceMidEffect)) {
		if (debugSettings->debugLogging) {
			logger::debug("Stance detected via MidEffect (Wolf 0x805): returning Mid");
		}
		return Stance::Mid;
	}
	if (stanceLowEffect && magicTarget->HasMagicEffect(stanceLowEffect)) {
		if (debugSettings->debugLogging) {
			logger::debug("Stance detected via LowEffect (Hawk 0x806): returning Low");
		}
		return Stance::Low;
	}
	
	// Fallback: Check active effects for stance keywords in the effect name
	// This catches cases where the effect FormIDs are different (custom patches, etc.)
	auto* activeEffects = magicTarget->GetActiveEffectList();
	if (activeEffects) {
		for (auto* effect : *activeEffects) {
			if (!effect || !effect->effect || !effect->effect->baseEffect) continue;
			
			auto* baseEffect = effect->effect->baseEffect;
			const char* effectName = baseEffect->GetName();
			const char* editorID = baseEffect->GetFormEditorID();
			
			if (effectName || editorID) {
				std::string nameStr = effectName ? effectName : "";
				std::string editorStr = editorID ? editorID : "";
				
				// Convert to lowercase for comparison
				std::transform(nameStr.begin(), nameStr.end(), nameStr.begin(), ::tolower);
				std::transform(editorStr.begin(), editorStr.end(), editorStr.begin(), ::tolower);
				
				// Check for bear/high stance (swapped)
				if ((nameStr.find("high") != std::string::npos || nameStr.find("bear") != std::string::npos) && 
				    (nameStr.find("stance") != std::string::npos || editorStr.find("stance") != std::string::npos)) {
					if (debugSettings->debugLogging) {
						logger::debug("Stance detected via FALLBACK (name='{}' editorID='{}'): returning High", 
							effectName ? effectName : "null", editorID ? editorID : "null");
					}
					return Stance::High;
				}
				// Check for wolf/mid stance
				if ((nameStr.find("mid") != std::string::npos || nameStr.find("wolf") != std::string::npos) && 
				    (nameStr.find("stance") != std::string::npos || editorStr.find("stance") != std::string::npos)) {
					if (debugSettings->debugLogging) {
						logger::debug("Stance detected via FALLBACK (name='{}' editorID='{}'): returning Mid", 
							effectName ? effectName : "null", editorID ? editorID : "null");
					}
					return Stance::Mid;
				}
				// Check for hawk/low stance (swapped)
				if ((nameStr.find("low") != std::string::npos || nameStr.find("hawk") != std::string::npos) && 
				    (nameStr.find("stance") != std::string::npos || editorStr.find("stance") != std::string::npos)) {
					if (debugSettings->debugLogging) {
						logger::debug("Stance detected via FALLBACK (name='{}' editorID='{}'): returning Low", 
							effectName ? effectName : "null", editorID ? editorID : "null");
					}
					return Stance::Low;
				}
			}
		}
	}
	
	return Stance::Neutral;
}

void WeaponAdjustManager::Init()
{
	// Initialize default offsets for all weapon types (neutral stance only at init)
	for (const auto& info : g_weaponTypes) {
		StanceOffsetKey key{ info.type, Stance::Neutral };
		weaponTypeOffsets[key] = WeaponOffset{};
	}
	
	// Ensure preset folder exists
	EnsurePresetFolderExists();
	
	// Load custom weapon type mappings (before loading presets)
	LoadCustomWeaponMappings();
	
	// Load all saved presets
	LoadAllPresets();
	
	// Initialize Stances NG integration
	InitStancesNG();
	
	// Register for animation events (will be done when player is available)
	RegisterAnimationEvents();
	
	logger::info("WeaponAdjustManager initialized");
}

void WeaponAdjustManager::OnSaveLoaded()
{
	logger::info("Save loaded - initializing Stances NG detection");
	saveLoaded = true;
	
	// Reset stances state to force re-initialization with the new save
	stancesInitialized = false;
	stanceHighEffect = nullptr;
	stanceMidEffect = nullptr;
	stanceLowEffect = nullptr;
	
	// Now initialize Stances NG (will succeed now that saveLoaded is true)
	InitStancesNG();
}

RE::NiNode* WeaponAdjustManager::GetFirstPersonNode()
{
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		return nullptr;
	}
	
	auto* firstPerson3D = player->Get3D(1);
	if (!firstPerson3D) {
		return nullptr;
	}
	
	return firstPerson3D->AsNode();
}

RE::NiNode* WeaponAdjustManager::FindNode(RE::NiNode* a_root, const char* a_name)
{
	if (!a_root || !a_name) {
		return nullptr;
	}
	
	auto* object = a_root->GetObjectByName(a_name);
	if (object) {
		return object->AsNode();
	}
	
	return nullptr;
}

RE::NiNode* WeaponAdjustManager::GetCachedSpineNode()
{
	// Get first-person node and check if it changed (skeleton reload, etc.)
	auto* fpNode = GetFirstPersonNode();
	if (!fpNode) {
		cachedFPNode = nullptr;
		cachedSpineNode = nullptr;
		return nullptr;
	}
	
	// If FP node changed, invalidate spine cache
	if (fpNode != cachedFPNode) {
		cachedFPNode = fpNode;
		cachedSpineNode = nullptr;
	}
	
	// If we have a cached spine node, validate it's still in the hierarchy
	if (cachedSpineNode) {
		// Quick validation - check parent chain still leads to fpNode
		// If the skeleton was reloaded, the cached pointer would be invalid
		// We validate by checking the node still exists in the hierarchy
		auto* testNode = cachedFPNode->GetObjectByName(cachedSpineNode->name);
		if (testNode && testNode->AsNode() == cachedSpineNode) {
			return cachedSpineNode;
		}
		// Cache invalid, need to re-lookup
		cachedSpineNode = nullptr;
	}
	
	// Look up spine node (try common names in order of likelihood)
	cachedSpineNode = FindNode(fpNode, "NPC Spine2 [Spn2]");
	if (!cachedSpineNode) cachedSpineNode = FindNode(fpNode, "NPC Spine1 [Spn1]");
	if (!cachedSpineNode) cachedSpineNode = FindNode(fpNode, "NPC Spine [Spn0]");
	if (!cachedSpineNode) cachedSpineNode = FindNode(fpNode, "Spine2");
	if (!cachedSpineNode) cachedSpineNode = FindNode(fpNode, "Spine1");
	
	return cachedSpineNode;
}

RE::NiMatrix3 WeaponAdjustManager::EulerToMatrix(float a_x, float a_y, float a_z)
{
	float cx = std::cos(a_x * DEG_TO_RAD);
	float sx = std::sin(a_x * DEG_TO_RAD);
	float cy = std::cos(a_y * DEG_TO_RAD);
	float sy = std::sin(a_y * DEG_TO_RAD);
	float cz = std::cos(a_z * DEG_TO_RAD);
	float sz = std::sin(a_z * DEG_TO_RAD);
	
	RE::NiMatrix3 result;
	result.entry[0][0] = cy * cz;
	result.entry[0][1] = -cy * sz;
	result.entry[0][2] = sy;
	result.entry[1][0] = sx * sy * cz + cx * sz;
	result.entry[1][1] = -sx * sy * sz + cx * cz;
	result.entry[1][2] = -sx * cy;
	result.entry[2][0] = -cx * sy * cz + sx * sz;
	result.entry[2][1] = cx * sy * sz + sx * cz;
	result.entry[2][2] = cx * cy;
	
	return result;
}

bool WeaponAdjustManager::IsPlayerInAction(RE::PlayerCharacter* a_player, const BlendSettings& a_blend)
{
	// Update currentActionType and return whether any action is active
	currentActionType = GetActiveActionType(a_player, a_blend);
	return currentActionType != ActiveActionType::None;
}

WeaponAdjustManager::ActiveActionType WeaponAdjustManager::GetActiveActionType(RE::PlayerCharacter* a_player, const BlendSettings& a_blend)
{
	if (!a_player) {
		return ActiveActionType::None;
	}
	
	auto* actorState = a_player->AsActorState();
	if (!actorState) {
		return ActiveActionType::None;
	}
	
	// Priority order: Block/Sprint (toggle states) > Bow > Magic > Attack
	// Block and Sprint use native detection as PRIMARY since they're held states
	// Attack/Bow/Magic use event-based detection with state fallbacks
	
	// Check shield bash FIRST - it's a distinct action from blocking
	// Detected via bashAttack event
	if (a_blend.blendDuringBlock && bashEventActive) {
		return ActiveActionType::ShieldBash;
	}
	
	// Check recoil - detected when attackStop fires before expected trigger event
	// This indicates attack was interrupted (hitting shield, wall, etc.)
	// Only return Recoil if blend-back hasn't been triggered yet
	if (a_blend.blendDuringAttack && recoilEventActive && !blendBackTriggered) {
		return ActiveActionType::Recoil;
	}
	
	// Check blocking (held state)
	// Use native IsBlocking() as primary - it's most reliable for held actions
	// But skip if we're in cooldown after BlockStop (to allow blend-back to complete)
	if (a_blend.blendDuringBlock) {
		if (blockStopCooldown <= 0.0f && a_player->IsBlocking()) {
			return ActiveActionType::Block;
		}
	}
	
	// Check sprinting (also a held state, high priority)
	// Skip if we received EndAnimatedCameraDelta or SprintStop (to allow blend-back)
	// Also skip during cooldown to prevent re-detection
	// Also skip if player is in the air - jump offset system handles that state
	if (a_blend.blendDuringSprint) {
		bool isInAir = a_player->IsInMidair();
		if (sprintStopCooldown <= 0.0f && !endAnimatedCameraDeltaReceived && !isInAir && actorState->IsSprinting()) {
			return ActiveActionType::Sprint;
		}
	}
	
	// Check bow draw state
	if (a_blend.blendDuringBowDraw) {
		// Animation event-based detection
		if (bowDrawEventActive) {
			return ActiveActionType::Bow;
		}
		
		// Fallback: ActorState check
		auto attackState = actorState->GetAttackState();
		if (attackState == RE::ATTACK_STATE_ENUM::kBowDraw ||
			attackState == RE::ATTACK_STATE_ENUM::kBowAttached ||
			attackState == RE::ATTACK_STATE_ENUM::kBowDrawn ||
			attackState == RE::ATTACK_STATE_ENUM::kBowReleasing ||
			attackState == RE::ATTACK_STATE_ENUM::kBowReleased ||
			attackState == RE::ATTACK_STATE_ENUM::kBowNextAttack ||
			attackState == RE::ATTACK_STATE_ENUM::kBowFollowThrough) {
			return ActiveActionType::Bow;
		}
	}
	
	// Check spell casting
	if (a_blend.blendDuringSpellCast) {
		// Animation event-based detection
		if (castEventActive) {
			return ActiveActionType::Magic;
		}
		
		// Fallback: IsCasting check
		if (a_player->IsCasting(nullptr)) {
			return ActiveActionType::Magic;
		}
	}
	
	// Check attack state (melee) - lower priority than held states
	if (a_blend.blendDuringAttack) {
		// Animation event-based detection (more precise)
		if (attackEventActive) {
			return ActiveActionType::Attack;
		}
		
		// Fallback: ActorState check
		auto attackState = actorState->GetAttackState();
		if (attackState != RE::ATTACK_STATE_ENUM::kNone) {
			// Check if it's a bow-related state (handled above)
			bool isBowState = (attackState == RE::ATTACK_STATE_ENUM::kBowDraw ||
				attackState == RE::ATTACK_STATE_ENUM::kBowAttached ||
				attackState == RE::ATTACK_STATE_ENUM::kBowDrawn ||
				attackState == RE::ATTACK_STATE_ENUM::kBowReleasing ||
				attackState == RE::ATTACK_STATE_ENUM::kBowReleased ||
				attackState == RE::ATTACK_STATE_ENUM::kBowNextAttack ||
				attackState == RE::ATTACK_STATE_ENUM::kBowFollowThrough);
			
			if (!isBowState) {
				return ActiveActionType::Attack;
			}
		}
	}
	
	// NOTE: GPMA is NOT returned here - it has its own separate blend system (gpmaBlendFactor)
	// that directly modifies combinedBlend. Including it here would cause double blending.
	
	return ActiveActionType::None;
}

const ActionBlendConfig& WeaponAdjustManager::GetActionConfig(const BlendSettings& a_blend, ActiveActionType a_type) const
{
	switch (a_type) {
	case ActiveActionType::Attack:
		// Use powerAttack config if current attack is a power attack
		return currentAttackIsPowerAttack ? a_blend.powerAttack : a_blend.attack;
	case ActiveActionType::Block:
		return a_blend.block;
	case ActiveActionType::ShieldBash:
		return a_blend.shieldBash;
	case ActiveActionType::Bow:
		return a_blend.bow;
	case ActiveActionType::Magic:
		return a_blend.magic;
	case ActiveActionType::Sprint:
		return a_blend.sprint;
	case ActiveActionType::Recoil:
		return a_blend.recoil;
	case ActiveActionType::GPMA:
		// GPMA has its own blend system (gpmaBlendFactor) - not using ActionBlendConfig
		// Fall through to default
	case ActiveActionType::None:
	default:
		return a_blend.attack;  // Default to attack settings
	}
}

bool WeaponAdjustManager::IsPlayerInAnimation(RE::PlayerCharacter* a_player, const BlendSettings& a_blend)
{
	if (!a_player) {
		return false;
	}
	
	if (!a_blend.blendDuringAnimation) {
		return false;
	}
	
	// Check if player is in a scripted/idle animation
	// This includes: furniture use, kill moves, scripted scenes, etc.
	
	// Check if in a synced animation (kill move, etc.)
	if (a_player->IsInKillMove()) {
		return true;
	}
	
	// Check movement state for jump/fall
	auto* actorState = a_player->AsActorState();
	if (actorState) {
		auto flyState = actorState->GetFlyState();
		if (flyState != RE::FLY_STATE::kNone) {
			return true;
		}
		
		auto sitSleepState = actorState->GetSitSleepState();
		if (sitSleepState != RE::SIT_SLEEP_STATE::kNormal) {
			return true;
		}
	}
	
	// Check if swimming (via ActorState)
	if (actorState) {
		// Swimming is indicated by specific movement flags or animation state
		// We can check the IsSwimming graph variable
		bool isSwimming = false;
		a_player->GetGraphVariableBool("IsSwimming", isSwimming);
		if (isSwimming) {
			return true;
		}
	}
	
	return false;
}

bool WeaponAdjustManager::GetCurrentAnimationTiming(RE::Actor* a_actor, float& a_duration, float& a_elapsed)
{
	if (!a_actor) {
		return false;
	}
	
	// Try to get animation timing from behavior graph
	// Skyrim's behavior graph has various variables we can query
	
	// Try common graph variable names for animation timing
	// Note: These variable names depend on the specific behavior file
	float animTime = 0.0f;
	float animDuration = 0.0f;
	
	// Try to get the animation time variable
	if (a_actor->GetGraphVariableFloat("animationTime", animTime) ||
	    a_actor->GetGraphVariableFloat("stateTime", animTime)) {
		a_elapsed = animTime;
		
		// Try to get duration - this is harder as it's not always exposed
		// For attacks, we can estimate based on weapon speed
		float speedMult = 1.0f;
		a_actor->GetGraphVariableFloat("weaponSpeedMult", speedMult);
		if (speedMult <= 0.0f) speedMult = 1.0f;
		
		// Base attack duration varies by weapon type, estimate ~1.0-1.5 seconds
		// This is a rough estimate - actual values depend on the animation
		a_duration = 1.2f / speedMult;
		
		return animTime > 0.0f;
	}
	
	return false;
}

void WeaponAdjustManager::UpdateActionBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends from frame rate spikes
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Update cooldowns (use original delta for accurate timing)
	if (blockStopCooldown > 0.0f) {
		blockStopCooldown = std::max(0.0f, blockStopCooldown - a_delta);
	}
	if (sprintStopCooldown > 0.0f) {
		sprintStopCooldown = std::max(0.0f, sprintStopCooldown - a_delta);
	}
	
	bool previousInAction = inAction;
	ActiveActionType previousActionType = currentActionType;
	inAction = IsPlayerInAction(a_player, a_blend);  // This also updates currentActionType
	
	// Track the last active action type for blend-back
	if (inAction && currentActionType != ActiveActionType::None) {
		lastActiveActionType = currentActionType;
	}
	
	// When transitioning from sprint to jump, instantly reset action blend
	// This prevents the offset from snapping to idle when jumping while sprinting
	if (previousInAction && previousActionType == ActiveActionType::Sprint && 
		!inAction && a_player->IsInMidair()) {
		actionBlendProgress = 0.0f;
		actionBlendFactor = 1.0f;
		if (settings->debugLogging) {
			logger::info("Sprint->Jump transition: instantly reset action blend to apply jump offset");
		}
	}
	
	// Reset blend-back tracking when new action starts (BEFORE checking shouldBlendBack)
	// This prevents old event flags from incorrectly triggering blend-back on new actions
	// EXCEPT when transitioning to Recoil - we want to keep recoilAttackStopReceived
	if (inAction && (!previousInAction || currentActionType != previousActionType)) {
		// Don't reset flags when transitioning TO Recoil - it needs recoilAttackStopReceived for blend-back
		if (currentActionType != ActiveActionType::Recoil) {
			blendBackTriggered = false;
			// Reset all event flags when starting a new/different action
			attackWinStartReceived = false;
			attackWinEndReceived = false;
			powerAttackEndingSoonReceived = false;
			currentAttackIsPowerAttack = false;
			bowReleaseReceived = false;
			spellFireReceived = false;
			blockStopReceived = false;
			blockAttackStopReceived = false;
			bashStopReceived = false;
			sprintStopReceived = false;
			endAnimatedCameraDeltaReceived = false;
			recoilAttackStopReceived = false;
		}
		
		if (settings->debugLogging && previousActionType != currentActionType) {
			const char* actionNames[] = { "None", "Attack", "Block", "ShieldBash", "Bow", "Magic", "Sprint", "Recoil", "GPMA" };
			logger::info("Action type changed: {} -> {}, flags {}",
				actionNames[static_cast<int>(previousActionType)],
				actionNames[static_cast<int>(currentActionType)],
				currentActionType == ActiveActionType::Recoil ? "preserved (recoil)" : "reset");
		}
	}
	
	// Get the blend config for the current action, or the LAST active action for blend-back
	const ActionBlendConfig& actionConfig = GetActionConfig(a_blend, 
		inAction ? currentActionType : lastActiveActionType);
	
	// Blend logic:
	// - When action starts: blend OUT of custom position (progress -> 1, factor -> minIntensity)
	// - When action ends OR trigger event received: blend BACK to custom position (progress -> 0, factor -> 1.0)
	
	// Determine if we should be blending back
	bool shouldBlendBack = false;
	
	if (!inAction) {
		// Action ended - definitely blend back
		shouldBlendBack = true;
	} else {
		// Check event-based triggers based on current action type
		bool eventReceived = false;
		
		switch (currentActionType) {
		case ActiveActionType::Attack:
			// For power attacks, automatically use SBF_PowerAttackEndingSoon regardless of dropdown
			if (currentAttackIsPowerAttack && powerAttackEndingSoonReceived) {
				eventReceived = true;
			} else if (!currentAttackIsPowerAttack) {
				// Regular attacks use the configured trigger
				switch (actionConfig.blendBackTrigger) {
				case BlendBackTrigger::AttackWinStart:
					eventReceived = attackWinStartReceived;
					break;
				case BlendBackTrigger::AttackWinEnd:
					eventReceived = attackWinEndReceived;
					break;
				default:
					break;
				}
			}
			// Power attacks without SBF event will fall back to AttackStop
			break;
			
		case ActiveActionType::Bow:
			if (actionConfig.blendBackTrigger == BlendBackTrigger::BowRelease) {
				eventReceived = bowReleaseReceived;
			}
			break;
			
		case ActiveActionType::Magic:
			if (actionConfig.blendBackTrigger == BlendBackTrigger::SpellFire) {
				eventReceived = spellFireReceived;
			}
			break;
			
		case ActiveActionType::Block:
			switch (actionConfig.blendBackTrigger) {
			case BlendBackTrigger::BlockStop:
				eventReceived = blockStopReceived;
				break;
			case BlendBackTrigger::BlockAttackStop:
				// attackStop can fire during blocking (parry/timed block)
				eventReceived = blockAttackStopReceived;
				break;
			default:
				break;
			}
			break;
			
		case ActiveActionType::ShieldBash:
			// Shield bash uses BashStop event
			if (actionConfig.blendBackTrigger == BlendBackTrigger::BashStop) {
				eventReceived = bashStopReceived;
			}
			break;
			
		case ActiveActionType::Sprint:
			// Sprint uses native detection (EndAnimatedCameraDelta/SprintStop), no extra trigger needed
			break;
			
		case ActiveActionType::Recoil:
			// Recoil always triggers immediate blend-back (recoilAttackStopReceived is set at detection)
			// The trigger event option is just for delay configuration
			eventReceived = recoilAttackStopReceived;
			break;
			
		default:
			break;
		}
		
		if (eventReceived) {
			// Check if delay has passed
			float timeSinceTrigger = currentGameTime - blendBackTriggerTime;
			if (timeSinceTrigger >= actionConfig.blendBackEventDelay) {
				shouldBlendBack = true;
			}
		}
	}
	
	// If we just started blending back, log it
	if (shouldBlendBack && !blendBackTriggered && inAction) {
		blendBackTriggered = true;
		if (settings->debugLogging) {
			const char* actionNames[] = { "None", "Attack", "Block", "ShieldBash", "Bow", "Magic", "Sprint", "Recoil", "GPMA" };
			logger::info("Starting blend-back while still in {} (trigger event)", 
				actionNames[static_cast<int>(currentActionType)]);
		}
	}
	
	// actionBlendProgress: 0 = full offset, 1 = min offset
	float targetProgress = shouldBlendBack ? 0.0f : 1.0f;
	float speed = shouldBlendBack ? actionConfig.blendOutSpeed : actionConfig.blendInSpeed;
	BlendType curveType = shouldBlendBack ? actionConfig.blendOutType : actionConfig.blendInType;
	
	// Store previous for logging
	float prevProgress = actionBlendProgress;
	
	// Update RAW progress toward target (use capped delta to prevent instant blends)
	float progressDelta = cappedDelta * speed;
	if (actionBlendProgress < targetProgress) {
		actionBlendProgress = std::min(targetProgress, actionBlendProgress + progressDelta);
	} else if (actionBlendProgress > targetProgress) {
		actionBlendProgress = std::max(targetProgress, actionBlendProgress - progressDelta);
	}
	
	// Apply blend curve to get the visual factor
	// progress 0 -> curvedProgress 0 -> factor 1.0 (full offset)
	// progress 1 -> curvedProgress 1 -> factor minIntensity
	float curvedProgress = ApplyBlendCurve(actionBlendProgress, curveType);
	
	// Convert curved progress to factor
	float blendRange = 1.0f - actionConfig.minIntensity;
	actionBlendFactor = 1.0f - curvedProgress * blendRange;
	actionBlendFactor = std::clamp(actionBlendFactor, actionConfig.minIntensity, 1.0f);
	
	// Debug logging - log while actively blending or on state change
	float targetFactor = shouldBlendBack ? 1.0f : actionConfig.minIntensity;
	bool isBlending = std::abs(actionBlendProgress - targetProgress) > 0.001f;
	static const char* actionNames[] = { "None", "Attack", "Block", "ShieldBash", "Bow", "Magic", "Sprint", "Recoil", "GPMA" };
	// Use lastActiveActionType for logging during blend-back to show which config is being used
	ActiveActionType logActionType = inAction ? currentActionType : lastActiveActionType;
	if (settings->debugLogging) {
		if (inAction != previousInAction || currentActionType != previousActionType) {
			logger::info("Action state change: inAction={}->{}, type={}, usingConfig={}, progress={:.3f}, factor={:.3f}, target={:.2f}",
				previousInAction, inAction, actionNames[static_cast<int>(currentActionType)],
				actionNames[static_cast<int>(logActionType)],
				actionBlendProgress, actionBlendFactor, targetFactor);
		} else if (isBlending) {
			// Log every frame while blending
			logger::info("Action[{}] blending: progress={:.3f}->{:.3f}, factor={:.3f}, target={:.2f}, speed={:.1f}, blendBack={}",
				actionNames[static_cast<int>(logActionType)],
				prevProgress, actionBlendProgress, actionBlendFactor, targetFactor, speed, shouldBlendBack);
		}
	}
	
	wasInAction = inAction;
	
	// Clean up recoil state when blend-back completes
	if (!inAction && actionBlendProgress <= 0.01f && (recoilEventActive || recoilAttackStopReceived)) {
		if (settings->debugLogging) {
			logger::info("Recoil blend-back complete, clearing recoil state");
		}
		recoilEventActive = false;
		recoilAttackStopReceived = false;
	}
}

void WeaponAdjustManager::UpdateAnimationBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends from frame rate spikes
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	bool previousInAnimation = inAnimation;
	inAnimation = IsPlayerInAnimation(a_player, a_blend);
	
	// animationBlendProgress is the RAW linear progress: 0 = full offset, 1 = min offset
	float targetProgress = inAnimation ? 1.0f : 0.0f;
	float speed = inAnimation ? a_blend.animationBlendInSpeed : a_blend.animationBlendOutSpeed;
	BlendType curveType = a_blend.animationBlendType;
	
	// Store previous for logging
	float prevProgress = animationBlendProgress;
	
	// Update RAW progress toward target (use capped delta to prevent instant blends)
	float progressDelta = cappedDelta * speed;
	if (animationBlendProgress < targetProgress) {
		animationBlendProgress = std::min(targetProgress, animationBlendProgress + progressDelta);
	} else if (animationBlendProgress > targetProgress) {
		animationBlendProgress = std::max(targetProgress, animationBlendProgress - progressDelta);
	}
	
	// Apply curve to get actual blend factor
	float curvedProgress = ApplyBlendCurve(animationBlendProgress, curveType);
	float blendRange = 1.0f - a_blend.animationMinIntensity;
	animationBlendFactor = 1.0f - curvedProgress * blendRange;
	animationBlendFactor = std::clamp(animationBlendFactor, a_blend.animationMinIntensity, 1.0f);
	
	// Debug logging on state change
	if (settings->debugLogging && inAnimation != previousInAnimation) {
		float targetFactor = inAnimation ? a_blend.animationMinIntensity : 1.0f;
		logger::info("Animation state change: inAnim={}->{}, progress={:.3f}, factor={:.3f}, target={:.2f}",
			previousInAnimation, inAnimation, animationBlendProgress, animationBlendFactor, targetFactor);
	}
	
	wasInAnimation = inAnimation;
}

void WeaponAdjustManager::UpdateEquipBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends from frame rate spikes or loading
	// 0.05s = 50ms, ensures at least ~20 frames worth of blending at any speed
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Check weapon drawn state from game
	auto* actorState = a_player->AsActorState();
	bool stateWeaponDrawn = actorState && actorState->IsWeaponDrawn();
	
	// Determine blend targets based on trigger settings
	float targetProgress;
	float speed;
	BlendType curveType;
	
	// Determine if we should be blending towards drawn (1.0) or sheathed (0.0)
	bool shouldBlendToDrawn = false;
	bool shouldBlendToSheathed = false;
	
	// Check if holster events are active - these take PRIORITY over drawn state
	bool holsterEventActive = sheatheEventActive || pitchOverrideReceived || unequipOutReceived;
	
	// Check holster trigger for sheathing FIRST (holster events take priority)
	if (!stateWeaponDrawn || holsterEventActive) {
		switch (a_blend.holsterTrigger) {
		case HolsterTrigger::StateChange:
			// Immediate: blend as soon as state changes
			shouldBlendToSheathed = !stateWeaponDrawn;
			break;
		case HolsterTrigger::PitchOverrideStart:
			// Early sheathe event - blend starts when pitchOverrideStart fires
			shouldBlendToSheathed = pitchOverrideReceived || sheatheEventActive || unequipOutReceived;
			if (!shouldBlendToSheathed && !stateWeaponDrawn) {
				shouldBlendToSheathed = true; // Fallback when fully sheathed
			}
			break;
		case HolsterTrigger::WeaponSheathe:
			// Start blend when weaponSheathe event fires
			shouldBlendToSheathed = sheatheEventActive || unequipOutReceived;
			if (!shouldBlendToSheathed && !stateWeaponDrawn) {
				shouldBlendToSheathed = true; // Fallback when fully sheathed
			}
			break;
		case HolsterTrigger::UnequipOut:
			// Wait for Unequip_Out event
			shouldBlendToSheathed = unequipOutReceived;
			if (!shouldBlendToSheathed && !stateWeaponDrawn) {
				shouldBlendToSheathed = true; // Fallback when fully sheathed
			}
			break;
		}
	}
	
	// Check equip trigger for drawing - only if NOT holstering
	// Holster events take priority over drawn state
	if (!holsterEventActive && (stateWeaponDrawn || drawEventActive || drawCompleteReceived)) {
		switch (a_blend.equipTrigger) {
		case EquipTrigger::StateChange:
			// Immediate: blend as soon as state changes
			shouldBlendToDrawn = stateWeaponDrawn;
			break;
		case EquipTrigger::BeginWeaponDraw:
			// Start blend when draw animation begins
			shouldBlendToDrawn = drawEventActive || drawCompleteReceived || stateWeaponDrawn;
			break;
		case EquipTrigger::WeaponDraw:
			// Wait until draw animation completes
			shouldBlendToDrawn = drawCompleteReceived || (stateWeaponDrawn && !drawEventActive);
			break;
		}
	}
	
	// Clear event flags when weapon is fully drawn
	if (stateWeaponDrawn && equipBlendProgress >= 0.99f) {
		drawEventActive = false;
		drawCompleteReceived = false;
	}
	// Clear event flags when weapon is fully sheathed
	if (!stateWeaponDrawn && equipBlendProgress <= 0.01f) {
		sheatheEventActive = false;
		pitchOverrideReceived = false;
		unequipOutReceived = false;
	}
	
	// Determine final target and speed
	// Note: with the priority system, both shouldn't be true, but handle it just in case
	if (shouldBlendToSheathed) {
		// Holster takes priority - blend out
		targetProgress = 0.0f;
		speed = a_blend.holsterBlendSpeed;
		curveType = a_blend.holsterBlendType;
		
		// Log holster event trigger
		static bool lastHolsterLogged = false;
		if (settings->debugLogging && holsterEventActive && !lastHolsterLogged) {
			logger::info("Holster blend triggered by event: pitchOverride={}, sheathe={}, unequipOut={}, trigger={}",
				pitchOverrideReceived, sheatheEventActive, unequipOutReceived,
				GetHolsterTriggerName(a_blend.holsterTrigger));
			lastHolsterLogged = true;
		}
		if (!holsterEventActive) {
			lastHolsterLogged = false;
		}
	} else if (shouldBlendToDrawn) {
		// Draw - blend in
		targetProgress = 1.0f;
		speed = a_blend.equipBlendSpeed;
		curveType = a_blend.equipBlendType;
	} else {
		// Neither - maintain current state
		targetProgress = equipBlendProgress;
		speed = 0.0f;
		curveType = a_blend.equipBlendType;
	}
	
	// Update weaponDrawn for other systems
	weaponDrawn = stateWeaponDrawn;
	
	// Log state changes
	if (settings->debugLogging && (weaponDrawn != wasWeaponDrawn)) {
		logger::info("Equip state change: drawn={} -> {}, progress={:.3f}, factor={:.3f}, equipTrigger={}, holsterTrigger={}",
			wasWeaponDrawn, weaponDrawn, equipBlendProgress, equipBlendFactor,
			GetEquipTriggerName(a_blend.equipTrigger), GetHolsterTriggerName(a_blend.holsterTrigger));
	}
	
	// Equip blend: 0 = weapon sheathed (no offset), 1 = weapon fully drawn (full offset)
	// When drawing: blend IN to offsets (0 -> 1)
	// When sheathing: blend OUT of offsets (1 -> 0)
	
	// Store previous progress for logging
	float prevProgress = equipBlendProgress;
	
	// Update raw progress toward target
	// Speed is "units per second" - higher = faster blending
	float progressDelta = cappedDelta * speed;
	if (equipBlendProgress < targetProgress) {
		equipBlendProgress = std::min(targetProgress, equipBlendProgress + progressDelta);
	} else if (equipBlendProgress > targetProgress) {
		equipBlendProgress = std::max(targetProgress, equipBlendProgress - progressDelta);
	}
	
	// Apply curve to get actual blend factor
	// For equip: progress 0 -> factor 0 (no offset), progress 1 -> factor 1 (full offset)
	equipBlendFactor = ApplyBlendCurve(equipBlendProgress, curveType);
	
	// Log EVERY frame while blending is happening
	bool isBlending = std::abs(equipBlendProgress - targetProgress) > 0.001f || 
	                  std::abs(prevProgress - targetProgress) > 0.001f;
	if (settings->debugLogging && isBlending) {
		logger::info("Equip blend: {:.1f}->{:.1f}, prog={:.3f}, factor={:.3f}, delta={:.4f}, speed={:.1f}, dt={:.4f}",
			prevProgress, equipBlendProgress, equipBlendProgress, equipBlendFactor, progressDelta, speed, a_delta);
	}
	
	wasWeaponDrawn = weaponDrawn;
}

void WeaponAdjustManager::UpdateSneakBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Check sneak state from player
	wasSneaking = isSneaking;
	isSneaking = a_player->IsSneaking();
	
	// Target: 0 = not sneaking, 1 = sneaking
	float targetProgress = isSneaking ? 1.0f : 0.0f;
	float speed = a_blend.sneakBlendSpeed;
	BlendType curveType = a_blend.sneakBlendType;
	
	// Update progress toward target
	float prevProgress = sneakBlendProgress;
	float progressDelta = cappedDelta * speed;
	
	if (sneakBlendProgress < targetProgress) {
		sneakBlendProgress = std::min(targetProgress, sneakBlendProgress + progressDelta);
	} else if (sneakBlendProgress > targetProgress) {
		sneakBlendProgress = std::max(targetProgress, sneakBlendProgress - progressDelta);
	}
	
	// Apply blend curve
	sneakBlendFactor = ApplyBlendCurve(sneakBlendProgress, curveType);
	
	// Debug logging on state change
	if (settings->debugLogging && isSneaking != wasSneaking) {
		logger::info("Sneak state change: sneaking={} -> {}, progress={:.3f}, factor={:.3f}",
			wasSneaking, isSneaking, sneakBlendProgress, sneakBlendFactor);
	}
	
	// Log while actively blending
	bool isBlending = std::abs(sneakBlendProgress - targetProgress) > 0.001f;
	if (settings->debugLogging && isBlending) {
		logger::info("Sneak blend: {:.3f}->{:.3f}, factor={:.3f}, target={:.1f}, speed={:.1f}",
			prevProgress, sneakBlendProgress, sneakBlendFactor, targetProgress, speed);
	}
}

void WeaponAdjustManager::UpdateJumpBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Check jump state from player - includes jumping and falling
	wasJumping = isJumping;
	
	// Use IsInMidair() - same method as FP Inertia, more reliable than GetFlyState()
	isJumping = a_player->IsInMidair();
	
	// Target: 0 = not jumping, 1 = jumping
	float targetProgress = isJumping ? 1.0f : 0.0f;
	float speed = a_blend.jumpBlendSpeed;
	BlendType curveType = a_blend.jumpBlendType;
	
	// Update progress toward target
	float prevProgress = jumpBlendProgress;
	float progressDelta = cappedDelta * speed;
	
	if (jumpBlendProgress < targetProgress) {
		jumpBlendProgress = std::min(targetProgress, jumpBlendProgress + progressDelta);
	} else if (jumpBlendProgress > targetProgress) {
		jumpBlendProgress = std::max(targetProgress, jumpBlendProgress - progressDelta);
	}
	
	// Apply blend curve
	jumpBlendFactor = ApplyBlendCurve(jumpBlendProgress, curveType);
	
	// Debug logging on state change
	if (settings->debugLogging && isJumping != wasJumping) {
		logger::info("Jump state change: jumping={} -> {}, progress={:.3f}, factor={:.3f}",
			wasJumping, isJumping, jumpBlendProgress, jumpBlendFactor);
	}
	
	// Log while actively blending
	bool isBlending = std::abs(jumpBlendProgress - targetProgress) > 0.001f;
	if (settings->debugLogging && isBlending) {
		logger::info("Jump blend: {:.3f}->{:.3f}, factor={:.3f}, target={:.1f}, speed={:.1f}",
			prevProgress, jumpBlendProgress, jumpBlendFactor, targetProgress, speed);
	}
}

void WeaponAdjustManager::UpdateSprintBlend(RE::PlayerCharacter* a_player, const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// Cap delta time to prevent instant blends
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Track previous state
	wasSprintingForOffset = isSprintingForOffset;
	
	// Detect sprint state - use the ActorState's IsSprinting() function
	// Note: This is for OFFSET blending, separate from action-based sprint detection
	auto* actorState = a_player ? a_player->AsActorState() : nullptr;
	isSprintingForOffset = actorState && actorState->IsSprinting();
	
	// Target: 0 = not sprinting, 1 = sprinting
	float targetProgress = isSprintingForOffset ? 1.0f : 0.0f;
	float speed = a_blend.sprintBlendSpeed;
	BlendType curveType = a_blend.sprintBlendType;
	
	// Update progress toward target
	float prevProgress = sprintBlendProgress;
	float progressDelta = cappedDelta * speed;
	
	if (sprintBlendProgress < targetProgress) {
		sprintBlendProgress = std::min(targetProgress, sprintBlendProgress + progressDelta);
	} else if (sprintBlendProgress > targetProgress) {
		sprintBlendProgress = std::max(targetProgress, sprintBlendProgress - progressDelta);
	}
	
	// Apply blend curve
	sprintBlendFactor = ApplyBlendCurve(sprintBlendProgress, curveType);
	
	// Debug logging on state change
	if (settings->debugLogging && isSprintingForOffset != wasSprintingForOffset) {
		logger::info("Sprint offset state change: sprinting={} -> {}, progress={:.3f}, factor={:.3f}",
			wasSprintingForOffset, isSprintingForOffset, sprintBlendProgress, sprintBlendFactor);
	}
	
	// Log while actively blending
	bool isBlending = std::abs(sprintBlendProgress - targetProgress) > 0.001f;
	if (settings->debugLogging && isBlending) {
		logger::info("Sprint offset blend: {:.3f}->{:.3f}, factor={:.3f}, target={:.1f}, speed={:.1f}",
			prevProgress, sprintBlendProgress, sprintBlendFactor, targetProgress, speed);
	}
}

void WeaponAdjustManager::UpdateGPMABlend(const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	auto* player = RE::PlayerCharacter::GetSingleton();
	
	// Cap delta time to prevent instant blends
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Poll bOffsetGPMA variable when polling is active or when GPMA is active
	if (player) {
		bool bOffsetGPMA = false;
		bool gotVariable = player->GetGraphVariableBool("bOffsetGPMA", bOffsetGPMA);
		
		if (gpmaPolling) {
			// Polling after activate press - looking for GPMA to start
			gpmaPollTimer += a_delta;
			
			if (gotVariable && bOffsetGPMA) {
				// GPMA animation started - activate blend-out
				gpmaActive = true;
				gpmaPolling = false;
				gpmaPollTimer = 0.0f;
				
				if (settings->debugLogging) {
					logger::info("GPMA: bOffsetGPMA=true detected, blending out offsets");
				}
			} else if (gpmaPollTimer >= GPMA_POLL_WINDOW) {
				// Polling window expired without GPMA starting
				gpmaPolling = false;
				gpmaPollTimer = 0.0f;
				
				if (settings->debugLogging) {
					logger::info("GPMA: Poll window expired, bOffsetGPMA never became true");
				}
			}
		} else if (gpmaActive) {
			// GPMA is active - check if it ended
			if (gotVariable && !bOffsetGPMA) {
				// GPMA animation ended - start blend-back
				gpmaActive = false;
				gpmaBlendingBack = true;
				
				if (settings->debugLogging) {
					logger::info("GPMA: bOffsetGPMA=false detected, blending back in");
				}
			}
		}
	}
	
	// Determine target and speed based on direction:
	// - gpmaActive = true: blend OUT (factor = 1, meaning no offset applied)
	// - gpmaBlendingBack = true: blend back IN (factor = 0, meaning full offset)
	// - both false: stay at current state (or at 0 if never activated)
	float targetProgress;
	float blendSpeed;
	if (gpmaActive) {
		targetProgress = 1.0f;  // Blend out
		blendSpeed = a_blend.gpmaBlendInSpeed;  // Speed to blend OUT offsets
	} else if (gpmaBlendingBack) {
		targetProgress = 0.0f;  // Blend back in
		blendSpeed = a_blend.gpmaBlendOutSpeed;  // Speed to blend IN offsets
	} else {
		// Not active and not blending back - stay at 0 (full offset)
		targetProgress = 0.0f;
		blendSpeed = a_blend.gpmaBlendOutSpeed;
	}
	
	// Update progress toward target
	float prevProgress = gpmaBlendProgress;
	float progressDelta = cappedDelta * blendSpeed;
	
	if (gpmaBlendProgress < targetProgress) {
		gpmaBlendProgress = std::min(targetProgress, gpmaBlendProgress + progressDelta);
	} else if (gpmaBlendProgress > targetProgress) {
		gpmaBlendProgress = std::max(targetProgress, gpmaBlendProgress - progressDelta);
	}
	
	// Apply blend curve for smooth transition
	gpmaBlendFactor = ApplyBlendCurve(gpmaBlendProgress, a_blend.gpmaBlendType);
	
	// Check if blend-back is complete
	if (gpmaBlendingBack && gpmaBlendProgress <= 0.001f) {
		gpmaBlendingBack = false;
		gpmaBlendProgress = 0.0f;
		gpmaBlendFactor = 0.0f;
		if (settings->debugLogging) {
			logger::info("GPMA blend-back complete");
		}
	}
	
	// Debug logging on blend state change
	if (settings->debugLogging && std::abs(gpmaBlendProgress - prevProgress) > 0.01f) {
		logger::info("GPMA blend: active={}, blendingBack={}, progress={:.3f}, factor={:.3f}, speed={:.1f}",
			gpmaActive, gpmaBlendingBack, gpmaBlendProgress, gpmaBlendFactor, blendSpeed);
	}
}

void WeaponAdjustManager::UpdateStanceBlend(const BlendSettings& a_blend, float a_delta)
{
	auto* settings = Settings::GetSingleton();
	
	// If already at target, nothing to do
	if (stanceBlendProgress >= 0.999f) {
		stanceBlendFactor = 1.0f;
		return;
	}
	
	// Cap delta time to prevent instant blends
	constexpr float MAX_DELTA_TIME = 0.05f;
	float cappedDelta = std::min(a_delta, MAX_DELTA_TIME);
	
	// Target: always 1.0 (blend to current stance is complete)
	float speed = a_blend.stanceBlendSpeed;
	BlendType curveType = a_blend.stanceBlendType;
	
	// Update progress toward target
	float prevProgress = stanceBlendProgress;
	float progressDelta = cappedDelta * speed;
	
	stanceBlendProgress = std::min(1.0f, stanceBlendProgress + progressDelta);
	
	// Apply blend curve
	stanceBlendFactor = ApplyBlendCurve(stanceBlendProgress, curveType);
	
	// Log while actively blending
	if (settings->debugLogging) {
		logger::info("Stance blend: {:.3f}->{:.3f}, factor={:.3f}, to={}",
			prevProgress, stanceBlendProgress, stanceBlendFactor, GetStanceName(currentStance));
	}
}

void WeaponAdjustManager::UpdateAnimTimingOverlay()
{
	auto* settings = Settings::GetSingleton();
	if (!settings->showAnimTimingOverlay) {
		return;
	}
	
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		currentAnimTiming.active = false;
		return;
	}
	
	// Determine the current action/animation for display
	std::string actionName = "Idle";
	bool hasActiveAnim = false;
	
	if (attackEventActive) {
		actionName = currentAttackIsPowerAttack ? "Power Attack" : "Attack";
		hasActiveAnim = true;
	} else if (bashEventActive) {
		actionName = "Shield Bash";
		hasActiveAnim = true;
	} else if (blockEventActive) {
		actionName = "Blocking";
		hasActiveAnim = true;
	} else if (bowDrawEventActive) {
		actionName = "Bow Draw";
		hasActiveAnim = true;
	} else if (castEventActive) {
		actionName = "Casting";
		hasActiveAnim = true;
	} else if (sprintEventActive) {
		actionName = "Sprinting";
		hasActiveAnim = true;
	} else if (recoilEventActive) {
		actionName = "Recoil (Precision)";
		hasActiveAnim = true;
	}
	
	// Update timing info
	currentAnimTiming.eventName = actionName;
	currentAnimTiming.active = hasActiveAnim;
	
	if (hasActiveAnim) {
		// Try to get animation timing from behavior graph
		float animTime = 0.0f;
		float stateTime = 0.0f;
		
		// Query multiple graph variables for timing info
		player->GetGraphVariableFloat("animationTime", animTime);
		player->GetGraphVariableFloat("stateTime", stateTime);
		
		// Use whichever has a value
		currentAnimTiming.graphElapsed = (animTime > 0.0f) ? animTime : stateTime;
		
		// Try to get duration info (less commonly available)
		float duration = 0.0f;
		if (player->GetGraphVariableFloat("animationDuration", duration) ||
		    player->GetGraphVariableFloat("Duration", duration) ||
		    player->GetGraphVariableFloat("stateTimeDuration", duration)) {
			currentAnimTiming.graphDuration = duration;
		} else {
			// Fallback: calculate from attack start time if available
			if (attackEventActive && attackEventStartTime > 0.0f) {
				float elapsed = currentGameTime - attackEventStartTime;
				currentAnimTiming.graphElapsed = elapsed;
				
				// Estimate duration based on weapon speed
				float speedMult = 1.0f;
				player->GetGraphVariableFloat("weaponSpeedMult", speedMult);
				if (speedMult <= 0.0f) speedMult = 1.0f;
				currentAnimTiming.graphDuration = currentAttackIsPowerAttack ? (1.8f / speedMult) : (1.0f / speedMult);
			}
		}
		
		currentAnimTiming.startTime = attackEventStartTime;
	} else {
		currentAnimTiming.graphElapsed = 0.0f;
		currentAnimTiming.graphDuration = 0.0f;
	}
}

void WeaponAdjustManager::ApplyOffsets(float a_delta)
{
	auto* settings = Settings::GetSingleton();
	if (!settings->enabled) {
		lastAppliedTransform.valid = false;
		return;
	}
	
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		return;
	}
	
	// Check if game is paused (console, menus, etc.)
	auto* ui = RE::UI::GetSingleton();
	bool isPaused = ui && (ui->GameIsPaused() || ui->numPausesGame > 0);
	
	// When paused, apply the cached transform directly to avoid state check issues
	// This prevents arms from disappearing when opening console
	if (isPaused && lastAppliedTransform.valid) {
		ApplyCachedTransform();
		return;
	}
	
	// Sanity check on delta time - prevent extreme values
	float effectiveDelta = a_delta;
	if (a_delta <= 0.0f || a_delta > 0.15f) {
		effectiveDelta = 0.0f;  // Freeze blend factors but still apply transforms
	}
	
	// Update current game time for animation event tracking (only when not paused)
	if (!isPaused) {
		currentGameTime += a_delta;
	}
	
	// Ensure we're registered for animation events
	if (!animEventsRegistered) {
		RegisterAnimationEvents();
	}
	
	// Only apply in first person
	auto* camera = RE::PlayerCamera::GetSingleton();
	if (!camera || !camera->IsInFirstPerson()) {
		// Reset blend factors when exiting first person
		actionBlendFactor = 1.0f;
		actionBlendProgress = 0.0f;
		animationBlendFactor = 1.0f;
		animationBlendProgress = 0.0f;
		equipBlendFactor = 0.0f;
		equipBlendProgress = 0.0f;
		sneakBlendFactor = 0.0f;
		sneakBlendProgress = 0.0f;
		jumpBlendFactor = 0.0f;
		jumpBlendProgress = 0.0f;
		sprintBlendFactor = 0.0f;
		sprintBlendProgress = 0.0f;
		lastAppliedTransform.valid = false;
		return;
	}
	
	// Get active offsets for current weapon and stance (normal, sneak, and jump variants)
	auto info = GetEquippedWeaponInfo();
	Stance detectedStance = GetCurrentStance();
	
	// Track stance changes for blending
	previousStance = currentStance;
	currentStance = detectedStance;
	
	// Get all 5 offset variants for current stance: Normal, Sneak, NormalJump, SneakJump, Sprint
	const WeaponOffset* normalOffset = nullptr;      // Grounded, not sneaking
	const WeaponOffset* sneakOffset = nullptr;       // Grounded, sneaking
	const WeaponOffset* normalJumpOffset = nullptr;  // Jumping, not sneaking
	const WeaponOffset* sneakJumpOffset = nullptr;   // Jumping, sneaking
	const WeaponOffset* sprintOffset = nullptr;      // Sprinting (overrides sneak)
	
	// Separate pointer for blend settings - used even when offset has no transform values
	// This is the primary offset for blend settings (equip/holster triggers, action blend configs, etc.)
	const WeaponOffset* settingsOffset = nullptr;
	
	{
		std::shared_lock lock(offsetMutex);
		
		// Try specific weapon offset first
		if (info.hasWeapon && !info.editorID.empty()) {
			// Look for settings offset (Normal variant, don't require HasOffset)
			SpecificWeaponStanceKey settingsKey{ info.editorID, currentStance, OffsetVariant::Normal };
			auto settingsIt = specificWeaponOffsets.find(settingsKey);
			if (settingsIt != specificWeaponOffsets.end()) {
				settingsOffset = &settingsIt->second;
			}
			
			// Normal variant (grounded, not sneaking)
			SpecificWeaponStanceKey normalKey{ info.editorID, currentStance, OffsetVariant::Normal };
			auto it = specificWeaponOffsets.find(normalKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				normalOffset = &it->second;
			}
			
			// Sneak variant (grounded, sneaking)
			SpecificWeaponStanceKey sneakKey{ info.editorID, currentStance, OffsetVariant::Sneak };
			it = specificWeaponOffsets.find(sneakKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				sneakOffset = &it->second;
			}
			
			// NormalJump variant (jumping, not sneaking)
			SpecificWeaponStanceKey normalJumpKey{ info.editorID, currentStance, OffsetVariant::NormalJump };
			it = specificWeaponOffsets.find(normalJumpKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				normalJumpOffset = &it->second;
			}
			
			// SneakJump variant (jumping, sneaking)
			SpecificWeaponStanceKey sneakJumpKey{ info.editorID, currentStance, OffsetVariant::SneakJump };
			it = specificWeaponOffsets.find(sneakJumpKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				sneakJumpOffset = &it->second;
			}
			
			// Sprint variant (sprinting, overrides sneak)
			SpecificWeaponStanceKey sprintKey{ info.editorID, currentStance, OffsetVariant::Sprint };
			it = specificWeaponOffsets.find(sprintKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				sprintOffset = &it->second;
			}
		}
		
		// Fall back to custom keyword-based weapon type (if this weapon matched a custom mapping)
		// Custom type offsets override base type even if all values are 0
		bool customTypeApplied = false;
		if (info.IsCustomType()) {
			// Look for settings offset from custom type
			if (!settingsOffset) {
				CustomWeaponTypeOffsetKey settingsKey{ info.customTypeName, currentStance, OffsetVariant::Normal };
				auto settingsIt = customWeaponTypeOffsets.find(settingsKey);
				if (settingsIt != customWeaponTypeOffsets.end()) {
					settingsOffset = &settingsIt->second;
				}
			}
			
			if (!normalOffset) {
				CustomWeaponTypeOffsetKey normalKey{ info.customTypeName, currentStance, OffsetVariant::Normal };
				auto it = customWeaponTypeOffsets.find(normalKey);
				if (it != customWeaponTypeOffsets.end()) {
					normalOffset = &it->second;
					customTypeApplied = true;
				}
			}
			if (!sneakOffset) {
				CustomWeaponTypeOffsetKey sneakKey{ info.customTypeName, currentStance, OffsetVariant::Sneak };
				auto it = customWeaponTypeOffsets.find(sneakKey);
				if (it != customWeaponTypeOffsets.end()) {
					sneakOffset = &it->second;
					customTypeApplied = true;
				}
			}
			if (!normalJumpOffset) {
				CustomWeaponTypeOffsetKey normalJumpKey{ info.customTypeName, currentStance, OffsetVariant::NormalJump };
				auto it = customWeaponTypeOffsets.find(normalJumpKey);
				if (it != customWeaponTypeOffsets.end()) {
					normalJumpOffset = &it->second;
					customTypeApplied = true;
				}
			}
			if (!sneakJumpOffset) {
				CustomWeaponTypeOffsetKey sneakJumpKey{ info.customTypeName, currentStance, OffsetVariant::SneakJump };
				auto it = customWeaponTypeOffsets.find(sneakJumpKey);
				if (it != customWeaponTypeOffsets.end()) {
					sneakJumpOffset = &it->second;
					customTypeApplied = true;
				}
			}
			if (!sprintOffset) {
				CustomWeaponTypeOffsetKey sprintKey{ info.customTypeName, currentStance, OffsetVariant::Sprint };
				auto it = customWeaponTypeOffsets.find(sprintKey);
				if (it != customWeaponTypeOffsets.end()) {
					sprintOffset = &it->second;
					customTypeApplied = true;
				}
			}
		}
		
		// Fall back to standard weapon type offset (only if custom type wasn't applied)
		// Custom types override base types even with 0 values
		if (!customTypeApplied) {
			// Look for settings offset from weapon type (don't require HasOffset)
			if (!settingsOffset && info.hasWeapon) {
				StanceOffsetKey settingsKey{ info.type, currentStance, OffsetVariant::Normal };
				auto settingsIt = weaponTypeOffsets.find(settingsKey);
				if (settingsIt != weaponTypeOffsets.end()) {
					settingsOffset = &settingsIt->second;
				}
			}
			
			if (!normalOffset && info.hasWeapon) {
				StanceOffsetKey normalKey{ info.type, currentStance, OffsetVariant::Normal };
				auto it = weaponTypeOffsets.find(normalKey);
				if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
					normalOffset = &it->second;
				}
			}
			if (!sneakOffset && info.hasWeapon) {
				StanceOffsetKey sneakKey{ info.type, currentStance, OffsetVariant::Sneak };
				auto it = weaponTypeOffsets.find(sneakKey);
				if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
					sneakOffset = &it->second;
				}
			}
			if (!normalJumpOffset && info.hasWeapon) {
				StanceOffsetKey normalJumpKey{ info.type, currentStance, OffsetVariant::NormalJump };
				auto it = weaponTypeOffsets.find(normalJumpKey);
				if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
					normalJumpOffset = &it->second;
				}
			}
			if (!sneakJumpOffset && info.hasWeapon) {
				StanceOffsetKey sneakJumpKey{ info.type, currentStance, OffsetVariant::SneakJump };
				auto it = weaponTypeOffsets.find(sneakJumpKey);
				if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
					sneakJumpOffset = &it->second;
				}
			}
			if (!sprintOffset && info.hasWeapon) {
				StanceOffsetKey sprintKey{ info.type, currentStance, OffsetVariant::Sprint };
				auto it = weaponTypeOffsets.find(sprintKey);
				if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
					sprintOffset = &it->second;
				}
			}
		}
	}
	
	// If no offsets at all and no settings offset, nothing to apply (but still allow stance blend to complete)
	if (!normalOffset && !sneakOffset && !normalJumpOffset && !sneakJumpOffset && !sprintOffset && !settingsOffset && stanceBlendFactor >= 0.999f) {
		return;
	}
	
	// Get blend settings from the settings offset (prioritized) or fallback to an offset with transforms
	// Settings offset is from the Normal variant and is used even when no transform values are set
	const BlendSettings& blendSettings = settingsOffset ? settingsOffset->blend : 
	                                     (normalOffset ? normalOffset->blend : 
	                                      (sneakOffset ? sneakOffset->blend : 
	                                       (sprintOffset ? sprintOffset->blend :
	                                        (normalJumpOffset ? normalJumpOffset->blend : 
	                                         (sneakJumpOffset ? sneakJumpOffset->blend : BlendSettings())))));
	
	// Log blend settings being used occasionally (only when debug logging enabled)
	if (settings->debugLogging) {
		static float blendSettingsLogTimer = 0.0f;
		blendSettingsLogTimer += a_delta;
		if (blendSettingsLogTimer > 10.0f) {
			logger::info("Blend settings: equipSpeed={:.1f}, holsterSpeed={:.1f}, attackIn={:.1f}, sprintSpeed={:.1f}",
				blendSettings.equipBlendSpeed, blendSettings.holsterBlendSpeed,
				blendSettings.attack.blendInSpeed, blendSettings.sprintBlendSpeed);
			blendSettingsLogTimer = 0.0f;
		}
	}
	
	// Update all blend factors (using effectiveDelta which is 0 when paused)
	UpdateEquipBlend(player, blendSettings, effectiveDelta);
	UpdateActionBlend(player, blendSettings, effectiveDelta);
	UpdateAnimationBlend(player, blendSettings, effectiveDelta);
	UpdateSneakBlend(player, blendSettings, effectiveDelta);
	UpdateJumpBlend(player, blendSettings, effectiveDelta);
	UpdateSprintBlend(player, blendSettings, effectiveDelta);
	UpdateGPMABlend(blendSettings, effectiveDelta);  // GPMA interact animation blending
	UpdateStanceBlend(blendSettings, effectiveDelta);
	if (!isPaused) {
		UpdateAnimTimingOverlay();
	}
	
	// Calculate combined blend factor
	// equipBlendFactor: 0 = sheathed, 1 = drawn
	// actionBlendFactor: 1 = normal, 0 = in action (min intensity)
	// animationBlendFactor: 1 = normal, 0 = in animation (min intensity)
	// gpmaBlendFactor: 0 = normal, 1 = blended out for GPMA animation
	// Combined: multiply equip by action/animation factors, then reduce by GPMA factor
	float baseBlend = equipBlendFactor * std::min(actionBlendFactor, animationBlendFactor);
	float combinedBlend = baseBlend * (1.0f - gpmaBlendFactor);  // GPMA blends out the entire offset
	
	// Debug logging for blend factors
	if (settings->debugLogging) {
		static float logTimer = 0.0f;
		logTimer += a_delta;
		if (logTimer > 1.0f) {  // Log every second
			logger::info("Blend factors: equip={:.2f}, action={:.2f}, anim={:.2f}, gpma={:.2f}, combined={:.2f}",
				equipBlendFactor, actionBlendFactor, animationBlendFactor, gpmaBlendFactor, combinedBlend);
			logTimer = 0.0f;
		}
	}
	
	// Skip if completely blended out
	if (combinedBlend <= 0.001f) {
		return;
	}
	
	// Calculate interpolated offset values for current stance (normal, sneak, jump variants)
	// Get values from normal offset (grounded, not sneaking) - or zero if not present
	float normalPosX = normalOffset ? normalOffset->posX : 0.0f;
	float normalPosY = normalOffset ? normalOffset->posY : 0.0f;
	float normalPosZ = normalOffset ? normalOffset->posZ : 0.0f;
	float normalRotX = normalOffset ? normalOffset->rotX : 0.0f;
	float normalRotY = normalOffset ? normalOffset->rotY : 0.0f;
	float normalRotZ = normalOffset ? normalOffset->rotZ : 0.0f;
	float normalScaleVal = normalOffset ? normalOffset->scale : 1.0f;
	
	// Get values from sneak offset (grounded, sneaking) - or use normal values if not present
	float sneakPosX = sneakOffset ? sneakOffset->posX : normalPosX;
	float sneakPosY = sneakOffset ? sneakOffset->posY : normalPosY;
	float sneakPosZ = sneakOffset ? sneakOffset->posZ : normalPosZ;
	float sneakRotX = sneakOffset ? sneakOffset->rotX : normalRotX;
	float sneakRotY = sneakOffset ? sneakOffset->rotY : normalRotY;
	float sneakRotZ = sneakOffset ? sneakOffset->rotZ : normalRotZ;
	float sneakScaleVal = sneakOffset ? sneakOffset->scale : normalScaleVal;
	
	// Get values from normalJump offset (jumping, not sneaking) - or use normal values if not present
	float normalJumpPosX = normalJumpOffset ? normalJumpOffset->posX : normalPosX;
	float normalJumpPosY = normalJumpOffset ? normalJumpOffset->posY : normalPosY;
	float normalJumpPosZ = normalJumpOffset ? normalJumpOffset->posZ : normalPosZ;
	float normalJumpRotX = normalJumpOffset ? normalJumpOffset->rotX : normalRotX;
	float normalJumpRotY = normalJumpOffset ? normalJumpOffset->rotY : normalRotY;
	float normalJumpRotZ = normalJumpOffset ? normalJumpOffset->rotZ : normalRotZ;
	float normalJumpScaleVal = normalJumpOffset ? normalJumpOffset->scale : normalScaleVal;
	
	// Get values from sneakJump offset (jumping, sneaking) - or use sneak values if not present
	float sneakJumpPosX = sneakJumpOffset ? sneakJumpOffset->posX : sneakPosX;
	float sneakJumpPosY = sneakJumpOffset ? sneakJumpOffset->posY : sneakPosY;
	float sneakJumpPosZ = sneakJumpOffset ? sneakJumpOffset->posZ : sneakPosZ;
	float sneakJumpRotX = sneakJumpOffset ? sneakJumpOffset->rotX : sneakRotX;
	float sneakJumpRotY = sneakJumpOffset ? sneakJumpOffset->rotY : sneakRotY;
	float sneakJumpRotZ = sneakJumpOffset ? sneakJumpOffset->rotZ : sneakRotZ;
	float sneakJumpScaleVal = sneakJumpOffset ? sneakJumpOffset->scale : sneakScaleVal;
	
	// Get values from sprint offset (sprinting) - or use normal values if not present
	float sprintPosX = sprintOffset ? sprintOffset->posX : normalPosX;
	float sprintPosY = sprintOffset ? sprintOffset->posY : normalPosY;
	float sprintPosZ = sprintOffset ? sprintOffset->posZ : normalPosZ;
	float sprintRotX = sprintOffset ? sprintOffset->rotX : normalRotX;
	float sprintRotY = sprintOffset ? sprintOffset->rotY : normalRotY;
	float sprintRotZ = sprintOffset ? sprintOffset->rotZ : normalRotZ;
	float sprintScaleVal = sprintOffset ? sprintOffset->scale : normalScaleVal;
	
	// Step 1: Interpolate between normal and sneak for base grounded state
	// sneakBlendFactor: 0 = use normal, 1 = use sneak
	float basePosX = normalPosX + (sneakPosX - normalPosX) * sneakBlendFactor;
	float basePosY = normalPosY + (sneakPosY - normalPosY) * sneakBlendFactor;
	float basePosZ = normalPosZ + (sneakPosZ - normalPosZ) * sneakBlendFactor;
	float baseRotX = normalRotX + (sneakRotX - normalRotX) * sneakBlendFactor;
	float baseRotY = normalRotY + (sneakRotY - normalRotY) * sneakBlendFactor;
	float baseRotZ = normalRotZ + (sneakRotZ - normalRotZ) * sneakBlendFactor;
	float baseScale = normalScaleVal + (sneakScaleVal - normalScaleVal) * sneakBlendFactor;
	
	// Step 1.5: Blend in sprint offset (sprinting overrides sneak/normal)
	// sprintBlendFactor: 0 = use base (sneak/normal), 1 = use sprint
	float groundPosX = basePosX + (sprintPosX - basePosX) * sprintBlendFactor;
	float groundPosY = basePosY + (sprintPosY - basePosY) * sprintBlendFactor;
	float groundPosZ = basePosZ + (sprintPosZ - basePosZ) * sprintBlendFactor;
	float groundRotX = baseRotX + (sprintRotX - baseRotX) * sprintBlendFactor;
	float groundRotY = baseRotY + (sprintRotY - baseRotY) * sprintBlendFactor;
	float groundRotZ = baseRotZ + (sprintRotZ - baseRotZ) * sprintBlendFactor;
	float groundScale = baseScale + (sprintScaleVal - baseScale) * sprintBlendFactor;
	
	// Step 2: Interpolate between normalJump and sneakJump for airborne state
	// sneakBlendFactor: 0 = use normalJump, 1 = use sneakJump
	float airPosX = normalJumpPosX + (sneakJumpPosX - normalJumpPosX) * sneakBlendFactor;
	float airPosY = normalJumpPosY + (sneakJumpPosY - normalJumpPosY) * sneakBlendFactor;
	float airPosZ = normalJumpPosZ + (sneakJumpPosZ - normalJumpPosZ) * sneakBlendFactor;
	float airRotX = normalJumpRotX + (sneakJumpRotX - normalJumpRotX) * sneakBlendFactor;
	float airRotY = normalJumpRotY + (sneakJumpRotY - normalJumpRotY) * sneakBlendFactor;
	float airRotZ = normalJumpRotZ + (sneakJumpRotZ - normalJumpRotZ) * sneakBlendFactor;
	float airScale = normalJumpScaleVal + (sneakJumpScaleVal - normalJumpScaleVal) * sneakBlendFactor;
	
	// Step 3: Interpolate between ground and air state
	// jumpBlendFactor: 0 = use ground state, 1 = use air state
	float targetPosX = groundPosX + (airPosX - groundPosX) * jumpBlendFactor;
	float targetPosY = groundPosY + (airPosY - groundPosY) * jumpBlendFactor;
	float targetPosZ = groundPosZ + (airPosZ - groundPosZ) * jumpBlendFactor;
	float targetRotX = groundRotX + (airRotX - groundRotX) * jumpBlendFactor;
	float targetRotY = groundRotY + (airRotY - groundRotY) * jumpBlendFactor;
	float targetRotZ = groundRotZ + (airRotZ - groundRotZ) * jumpBlendFactor;
	float targetScale = groundScale + (airScale - groundScale) * jumpBlendFactor;
	
	// If stance just changed, capture current applied values as blend source
	if (currentStance != previousStance) {
		// Capture the last applied transform as our "from" values
		if (lastAppliedTransform.valid) {
			stanceFromPosX = lastAppliedTransform.posX;
			stanceFromPosY = lastAppliedTransform.posY;
			stanceFromPosZ = lastAppliedTransform.posZ;
			stanceFromRotX = lastAppliedTransform.rotX;
			stanceFromRotY = lastAppliedTransform.rotY;
			stanceFromRotZ = lastAppliedTransform.rotZ;
			stanceFromScale = lastAppliedTransform.scale;
		} else {
			// No previous transform, start from zero
			stanceFromPosX = stanceFromPosY = stanceFromPosZ = 0.0f;
			stanceFromRotX = stanceFromRotY = stanceFromRotZ = 0.0f;
			stanceFromScale = 1.0f;
		}
		stanceBlendProgress = 0.0f;
		stanceBlendFactor = 0.0f;
		if (settings->debugLogging) {
			logger::info("Stance change: {} -> {}, capturing from ({:.2f}, {:.2f}, {:.2f})", 
				GetStanceName(previousStance), GetStanceName(currentStance),
				stanceFromPosX, stanceFromPosY, stanceFromPosZ);
		}
	}
	
	// Step 4: Interpolate between captured stance values and target stance values
	// stanceBlendFactor: 0 = captured (previous) values, 1 = target (current) values
	float finalPosX = stanceFromPosX + (targetPosX - stanceFromPosX) * stanceBlendFactor;
	float finalPosY = stanceFromPosY + (targetPosY - stanceFromPosY) * stanceBlendFactor;
	float finalPosZ = stanceFromPosZ + (targetPosZ - stanceFromPosZ) * stanceBlendFactor;
	float finalRotX = stanceFromRotX + (targetRotX - stanceFromRotX) * stanceBlendFactor;
	float finalRotY = stanceFromRotY + (targetRotY - stanceFromRotY) * stanceBlendFactor;
	float finalRotZ = stanceFromRotZ + (targetRotZ - stanceFromRotZ) * stanceBlendFactor;
	float finalScale = stanceFromScale + (targetScale - stanceFromScale) * stanceBlendFactor;
	
	// Check if we have any offset to apply
	bool hasOffset = std::abs(finalPosX) > 0.001f || std::abs(finalPosY) > 0.001f || std::abs(finalPosZ) > 0.001f ||
	                 std::abs(finalRotX) > 0.001f || std::abs(finalRotY) > 0.001f || std::abs(finalRotZ) > 0.001f ||
	                 std::abs(finalScale - 1.0f) > 0.001f;
	
	if (!hasOffset) {
		lastAppliedTransform.valid = false;
		return;
	}
	
	// Cache the transform for pause stability
	lastAppliedTransform.posX = finalPosX;
	lastAppliedTransform.posY = finalPosY;
	lastAppliedTransform.posZ = finalPosZ;
	lastAppliedTransform.rotX = finalRotX;
	lastAppliedTransform.rotY = finalRotY;
	lastAppliedTransform.rotZ = finalRotZ;
	lastAppliedTransform.scale = finalScale;
	lastAppliedTransform.combinedBlend = combinedBlend;
	lastAppliedTransform.valid = true;
	
	// Get cached spine node (avoids per-frame lookups)
	RE::NiNode* targetNode = GetCachedSpineNode();
	if (!targetNode) {
		return;
	}
	
	auto* fpNode = cachedFPNode;  // Use cached FP node for scene graph update
	
	// Apply blended position offset
	targetNode->local.translate.x += finalPosX * combinedBlend;
	targetNode->local.translate.y += finalPosY * combinedBlend;
	targetNode->local.translate.z += finalPosZ * combinedBlend;
	
	// Apply blended rotation offset if any
	if (std::abs(finalRotX) > 0.001f || std::abs(finalRotY) > 0.001f || std::abs(finalRotZ) > 0.001f) {
		float blendedRotX = finalRotX * combinedBlend;
		float blendedRotY = finalRotY * combinedBlend;
		float blendedRotZ = finalRotZ * combinedBlend;
		RE::NiMatrix3 rotMatrix = EulerToMatrix(blendedRotX, blendedRotY, blendedRotZ);
		targetNode->local.rotate = targetNode->local.rotate * rotMatrix;
	}
	
	// Apply blended scale if different from 1.0
	if (std::abs(finalScale - 1.0f) > 0.001f) {
		float blendedScale = 1.0f + (finalScale - 1.0f) * combinedBlend;
		targetNode->local.scale *= blendedScale;
	}
	
	// Update the scene graph
	RE::NiUpdateData updateData;
	updateData.flags = RE::NiUpdateData::Flag::kDirty;
	fpNode->Update(updateData);
}

void WeaponAdjustManager::ApplyCachedTransform()
{
	// Get cached spine node (avoids per-frame lookups)
	RE::NiNode* targetNode = GetCachedSpineNode();
	if (!targetNode) {
		return;
	}
	
	auto* fpNode = cachedFPNode;  // Use cached FP node for scene graph update
	
	float blend = lastAppliedTransform.combinedBlend;
	
	// Apply cached position offset
	targetNode->local.translate.x += lastAppliedTransform.posX * blend;
	targetNode->local.translate.y += lastAppliedTransform.posY * blend;
	targetNode->local.translate.z += lastAppliedTransform.posZ * blend;
	
	// Apply cached rotation offset if any
	if (std::abs(lastAppliedTransform.rotX) > 0.001f || 
	    std::abs(lastAppliedTransform.rotY) > 0.001f || 
	    std::abs(lastAppliedTransform.rotZ) > 0.001f) {
		float blendedRotX = lastAppliedTransform.rotX * blend;
		float blendedRotY = lastAppliedTransform.rotY * blend;
		float blendedRotZ = lastAppliedTransform.rotZ * blend;
		RE::NiMatrix3 rotMatrix = EulerToMatrix(blendedRotX, blendedRotY, blendedRotZ);
		targetNode->local.rotate = targetNode->local.rotate * rotMatrix;
	}
	
	// Apply cached scale if different from 1.0
	if (std::abs(lastAppliedTransform.scale - 1.0f) > 0.001f) {
		float blendedScale = 1.0f + (lastAppliedTransform.scale - 1.0f) * blend;
		targetNode->local.scale *= blendedScale;
	}
	
	// Update the scene graph
	RE::NiUpdateData updateData;
	updateData.flags = RE::NiUpdateData::Flag::kDirty;
	fpNode->Update(updateData);
}

WeaponAdjustManager::EquippedWeaponInfo WeaponAdjustManager::GetEquippedWeaponInfo() const
{
	EquippedWeaponInfo info;
	
	auto* player = RE::PlayerCharacter::GetSingleton();
	if (!player) {
		return info;
	}
	
	// Check right hand first (primary weapon)
	auto* rightEquip = player->GetEquippedObject(false);
	if (rightEquip && rightEquip->IsWeapon()) {
		auto* weapon = rightEquip->As<RE::TESObjectWEAP>();
		if (weapon) {
			info.hasWeapon = true;
			info.type = weapon->GetWeaponType();
			info.formID = weapon->GetFormID();
			info.displayName = weapon->GetName();
			
			// Check if this is the same weapon as last frame (cache hit)
			if (info.formID == cachedWeaponFormID && !cachedEditorID.empty()) {
				// Use cached values (avoids string allocation and keyword matching)
				info.editorID = cachedEditorID;
				info.customTypeName = cachedCustomTypeName;
			} else {
			// Cache miss - need to look up EditorID and custom type
			// Get EditorID (requires Native EditorID Fix for reliable results)
			const char* editorID = weapon->GetFormEditorID();
			if (editorID && editorID[0] != '\0') {
				info.editorID = editorID;
			} else {
				// Fallback to FormID as hex string (shouldn't happen with Native EditorID Fix installed)
				info.editorID = std::format("0x{:08X}", info.formID);
				logger::warn("Weapon {} has no EditorID - Native EditorID Fix may not be installed", info.formID);
			}
				
				// Check for custom weapon type mappings (sorted by specificity - most keywords first)
				// Priority: Specific weapon > Custom type > Standard type
				auto* settings = Settings::GetSingleton();
				for (const auto& mapping : customWeaponMappings) {
					if (mapping.Matches(weapon)) {
						info.customTypeName = mapping.displayName;
						if (settings->debugLogging) {
							logger::info("Weapon '{}' matched custom type '{}'", info.displayName, mapping.displayName);
						}
						break;  // First match wins (most specific due to sorting)
					} else if (settings->debugLogging) {
						// Log why it didn't match
						for (auto* keyword : mapping.keywords) {
							if (keyword && !weapon->HasKeyword(keyword)) {
								logger::debug("  Mapping '{}' failed: weapon missing keyword '{}'", 
									mapping.displayName, keyword->GetFormEditorID() ? keyword->GetFormEditorID() : "unknown");
							}
						}
					}
				}
				
				// Update cache for next frame
				cachedWeaponFormID = info.formID;
				cachedEditorID = info.editorID;
				cachedCustomTypeName = info.customTypeName;
			}
		}
	} else {
		// No weapon equipped - clear cache
		if (cachedWeaponFormID != 0) {
			cachedWeaponFormID = 0;
			cachedEditorID.clear();
			cachedCustomTypeName.clear();
		}
	}
	
	return info;
}

WeaponOffset& WeaponAdjustManager::GetWeaponTypeOffset(RE::WEAPON_TYPE a_type, Stance a_stance, OffsetVariant a_variant)
{
	std::shared_lock lock(offsetMutex);
	StanceOffsetKey key{ a_type, a_stance, a_variant };
	auto it = weaponTypeOffsets.find(key);
	if (it != weaponTypeOffsets.end()) {
		return it->second;
	}
	
	// If stance-specific offset doesn't exist, try neutral stance (with same variant)
	if (a_stance != Stance::Neutral) {
		StanceOffsetKey neutralKey{ a_type, Stance::Neutral, a_variant };
		it = weaponTypeOffsets.find(neutralKey);
		if (it != weaponTypeOffsets.end()) {
			return it->second;
		}
	}
	
	// Create and return a new empty offset
	lock.unlock();
	std::unique_lock writeLock(offsetMutex);
	return weaponTypeOffsets[key];
}

void WeaponAdjustManager::SetWeaponTypeOffset(RE::WEAPON_TYPE a_type, const WeaponOffset& a_offset, Stance a_stance, OffsetVariant a_variant)
{
	std::unique_lock lock(offsetMutex);
	StanceOffsetKey key{ a_type, a_stance, a_variant };
	weaponTypeOffsets[key] = a_offset;
	isDirty = true;
}

bool WeaponAdjustManager::HasWeaponTypeOffset(RE::WEAPON_TYPE a_type, Stance a_stance, OffsetVariant a_variant) const
{
	std::shared_lock lock(offsetMutex);
	StanceOffsetKey key{ a_type, a_stance, a_variant };
	auto it = weaponTypeOffsets.find(key);
	return it != weaponTypeOffsets.end() && it->second.HasOffset();
}

// Custom weapon type offset functions
WeaponOffset& WeaponAdjustManager::GetCustomWeaponTypeOffset(const std::string& a_customTypeName, Stance a_stance, OffsetVariant a_variant)
{
	std::shared_lock lock(offsetMutex);
	CustomWeaponTypeOffsetKey key{ a_customTypeName, a_stance, a_variant };
	auto it = customWeaponTypeOffsets.find(key);
	if (it != customWeaponTypeOffsets.end()) {
		return it->second;
	}
	
	// If stance-specific offset doesn't exist, try neutral stance (with same variant)
	if (a_stance != Stance::Neutral) {
		CustomWeaponTypeOffsetKey neutralKey{ a_customTypeName, Stance::Neutral, a_variant };
		it = customWeaponTypeOffsets.find(neutralKey);
		if (it != customWeaponTypeOffsets.end()) {
			return it->second;
		}
	}
	
	// Create and return a new empty offset
	lock.unlock();
	std::unique_lock writeLock(offsetMutex);
	return customWeaponTypeOffsets[key];
}

void WeaponAdjustManager::SetCustomWeaponTypeOffset(const std::string& a_customTypeName, const WeaponOffset& a_offset, Stance a_stance, OffsetVariant a_variant)
{
	std::unique_lock lock(offsetMutex);
	CustomWeaponTypeOffsetKey key{ a_customTypeName, a_stance, a_variant };
	customWeaponTypeOffsets[key] = a_offset;
	isDirty = true;
}

bool WeaponAdjustManager::HasCustomWeaponTypeOffset(const std::string& a_customTypeName, Stance a_stance, OffsetVariant a_variant) const
{
	std::shared_lock lock(offsetMutex);
	CustomWeaponTypeOffsetKey key{ a_customTypeName, a_stance, a_variant };
	auto it = customWeaponTypeOffsets.find(key);
	// Custom types are considered "present" even with all-zero values (they override base type)
	return it != customWeaponTypeOffsets.end();
}

std::vector<std::string> WeaponAdjustManager::GetCustomWeaponTypeNames() const
{
	std::vector<std::string> names;
	names.reserve(customWeaponMappings.size());
	for (const auto& mapping : customWeaponMappings) {
		names.push_back(mapping.displayName);
	}
	return names;
}

void WeaponAdjustManager::LoadCustomWeaponMappings()
{
	auto* settings = Settings::GetSingleton();
	customWeaponMappings.clear();
	
	// Path to weapon mappings folder
	std::filesystem::path mappingsPath = "Data/SKSE/Plugins/FPWeaponAdjust/WeaponTypeMappings";
	
	// Create folder if it doesn't exist
	if (!std::filesystem::exists(mappingsPath)) {
		std::error_code ec;
		std::filesystem::create_directories(mappingsPath, ec);
		if (ec) {
			logger::warn("Failed to create WeaponTypeMappings folder: {}", ec.message());
		}
		return;
	}
	
	// Iterate through all .txt files in the folder
	for (const auto& entry : std::filesystem::directory_iterator(mappingsPath)) {
		if (!entry.is_regular_file()) continue;
		
		std::string filename = entry.path().filename().string();
		std::string ext = entry.path().extension().string();
		
		// Convert extension to lowercase for comparison
		std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
		if (ext != ".txt") continue;
		
		logger::info("Loading custom weapon mappings from: {}", filename);
		
		// Read the file
		std::ifstream file(entry.path());
		if (!file.is_open()) {
			logger::warn("Failed to open mapping file: {}", filename);
			continue;
		}
		
		std::string line;
		int lineNum = 0;
		while (std::getline(file, line)) {
			lineNum++;
			
			// Skip empty lines
			if (line.empty()) continue;
			
			// Skip comment lines
			if (line[0] == '#' || (line.length() >= 2 && line[0] == '/' && line[1] == '/')) continue;
			
			// Trim whitespace
			size_t start = line.find_first_not_of(" \t\r\n");
			size_t end = line.find_last_not_of(" \t\r\n");
			if (start == std::string::npos) continue;
			line = line.substr(start, end - start + 1);
			
			// Parse: Keywords=DisplayName
			size_t equalsPos = line.find('=');
			if (equalsPos == std::string::npos) {
				logger::warn("{}:{}: Invalid format, expected 'Keywords=DisplayName'", filename, lineNum);
				continue;
			}
			
			std::string keywordsPart = line.substr(0, equalsPos);
			std::string displayName = line.substr(equalsPos + 1);
			
			// Trim display name
			start = displayName.find_first_not_of(" \t");
			end = displayName.find_last_not_of(" \t");
			if (start == std::string::npos || displayName.empty()) {
				logger::warn("{}:{}: Empty display name", filename, lineNum);
				continue;
			}
			displayName = displayName.substr(start, end - start + 1);
			
			// Parse keywords (comma-separated)
			CustomWeaponMapping mapping;
			mapping.displayName = displayName;
			
			std::stringstream ss(keywordsPart);
			std::string keyword;
			while (std::getline(ss, keyword, ',')) {
				// Trim whitespace from keyword
				start = keyword.find_first_not_of(" \t");
				end = keyword.find_last_not_of(" \t");
				if (start != std::string::npos) {
					keyword = keyword.substr(start, end - start + 1);
					if (!keyword.empty()) {
						mapping.keywordEditorIDs.push_back(keyword);
					}
				}
			}
			
			if (mapping.keywordEditorIDs.empty()) {
				logger::warn("{}:{}: No keywords specified", filename, lineNum);
				continue;
			}
			
			// Resolve keywords to forms
			bool allFound = true;
			for (const auto& editorID : mapping.keywordEditorIDs) {
				auto* keywordForm = RE::TESForm::LookupByEditorID<RE::BGSKeyword>(editorID);
				if (keywordForm) {
					mapping.keywords.push_back(keywordForm);
				} else {
					logger::warn("{}:{}: Keyword '{}' not found", filename, lineNum, editorID);
					allFound = false;
				}
			}
			
			if (!allFound || mapping.keywords.empty()) {
				logger::warn("{}:{}: Skipping mapping '{}' due to missing keywords", filename, lineNum, displayName);
				continue;
			}
			
			logger::info("  Loaded mapping: {} -> {} ({} keywords)", 
				keywordsPart, displayName, mapping.keywords.size());
			customWeaponMappings.push_back(std::move(mapping));
		}
	}
	
	// Sort by keyword count (descending) for priority matching
	std::sort(customWeaponMappings.begin(), customWeaponMappings.end());
	
	logger::info("Loaded {} custom weapon type mappings", customWeaponMappings.size());
}

WeaponOffset& WeaponAdjustManager::GetSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance, OffsetVariant a_variant)
{
	std::shared_lock lock(offsetMutex);
	SpecificWeaponStanceKey key{ a_editorID, a_stance, a_variant };
	auto it = specificWeaponOffsets.find(key);
	if (it != specificWeaponOffsets.end()) {
		return it->second;
	}
	
	// If stance-specific offset doesn't exist, try neutral stance (with same variant)
	if (a_stance != Stance::Neutral) {
		SpecificWeaponStanceKey neutralKey{ a_editorID, Stance::Neutral, a_variant };
		it = specificWeaponOffsets.find(neutralKey);
		if (it != specificWeaponOffsets.end()) {
			return it->second;
		}
	}
	
	// Create and return a new empty offset
	lock.unlock();
	std::unique_lock writeLock(offsetMutex);
	return specificWeaponOffsets[key];
}

void WeaponAdjustManager::SetSpecificWeaponOffset(const std::string& a_editorID, const WeaponOffset& a_offset, Stance a_stance, OffsetVariant a_variant)
{
	std::unique_lock lock(offsetMutex);
	SpecificWeaponStanceKey key{ a_editorID, a_stance, a_variant };
	specificWeaponOffsets[key] = a_offset;
	isDirty = true;
}

bool WeaponAdjustManager::HasSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance, OffsetVariant a_variant) const
{
	std::shared_lock lock(offsetMutex);
	SpecificWeaponStanceKey key{ a_editorID, a_stance, a_variant };
	return specificWeaponOffsets.find(key) != specificWeaponOffsets.end();
}

void WeaponAdjustManager::RemoveSpecificWeaponOffset(const std::string& a_editorID, Stance a_stance, OffsetVariant a_variant)
{
	std::unique_lock lock(offsetMutex);
	SpecificWeaponStanceKey key{ a_editorID, a_stance, a_variant };
	specificWeaponOffsets.erase(key);
	isDirty = true;
}

const WeaponOffset& WeaponAdjustManager::GetActiveOffset() const
{
	auto info = GetEquippedWeaponInfo();
	if (!info.hasWeapon) {
		return emptyOffset;
	}
	
	Stance activeStance = GetCurrentStance();
	
	std::shared_lock lock(offsetMutex);
	
	// Check for specific weapon + stance offset first
	if (!info.editorID.empty()) {
		SpecificWeaponStanceKey specificKey{ info.editorID, activeStance };
		auto it = specificWeaponOffsets.find(specificKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			return it->second;
		}
		
		// Try specific weapon with neutral stance
		if (activeStance != Stance::Neutral) {
			SpecificWeaponStanceKey neutralKey{ info.editorID, Stance::Neutral };
			it = specificWeaponOffsets.find(neutralKey);
			if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
				return it->second;
			}
		}
	}
	
	// Fall back to weapon type + stance offset
	StanceOffsetKey typeKey{ info.type, activeStance };
	auto it = weaponTypeOffsets.find(typeKey);
	if (it != weaponTypeOffsets.end() && it->second.HasOffset()) {
		return it->second;
	}
	
	// Try weapon type with neutral stance
	if (activeStance != Stance::Neutral) {
		StanceOffsetKey neutralKey{ info.type, Stance::Neutral };
		it = weaponTypeOffsets.find(neutralKey);
		if (it != weaponTypeOffsets.end()) {
			return it->second;
		}
	}
	
	return emptyOffset;
}

WeaponOffset& WeaponAdjustManager::GetActiveOffsetMutable()
{
	auto info = GetEquippedWeaponInfo();
	if (!info.hasWeapon) {
		return emptyOffset;
	}
	
	Stance activeStance = GetCurrentStance();
	
	std::unique_lock lock(offsetMutex);
	
	// Check for specific weapon offset first
	if (!info.editorID.empty()) {
		SpecificWeaponStanceKey key{ info.editorID, activeStance };
		auto it = specificWeaponOffsets.find(key);
		if (it != specificWeaponOffsets.end()) {
			return it->second;
		}
	}
	
	// Fall back to weapon type offset
	StanceOffsetKey key{ info.type, activeStance };
	auto it = weaponTypeOffsets.find(key);
	if (it != weaponTypeOffsets.end()) {
		return it->second;
	}
	
	return emptyOffset;
}

std::filesystem::path WeaponAdjustManager::GetPresetFolderPath() const
{
	auto* settings = Settings::GetSingleton();
	return std::filesystem::path("Data/SKSE/Plugins") / settings->presetFolder;
}

std::filesystem::path WeaponAdjustManager::GetWeaponTypePresetsPath() const
{
	auto* settings = Settings::GetSingleton();
	return GetPresetFolderPath() / (settings->activePreset + ".json");
}

std::filesystem::path WeaponAdjustManager::GetWeaponTypePresetsPath(const std::string& a_presetName) const
{
	return GetPresetFolderPath() / (a_presetName + ".json");
}

std::string WeaponAdjustManager::GetActivePresetName() const
{
	auto* settings = Settings::GetSingleton();
	return settings->activePreset;
}

std::vector<std::string> WeaponAdjustManager::GetAvailablePresets() const
{
	std::vector<std::string> presets;
	
	auto folderPath = GetPresetFolderPath();
	if (!std::filesystem::exists(folderPath)) {
		return presets;
	}
	
	for (const auto& entry : std::filesystem::directory_iterator(folderPath)) {
		// Only include .json files, exclude the Weapons directory
		if (entry.is_regular_file() && entry.path().extension() == ".json") {
			std::string name = entry.path().stem().string();
			presets.push_back(name);
		}
	}
	
	// Sort alphabetically
	std::sort(presets.begin(), presets.end());
	
	return presets;
}

void WeaponAdjustManager::SwitchToPreset(const std::string& a_presetName)
{
	auto* settings = Settings::GetSingleton();
	
	// Check if preset file exists
	auto presetPath = GetWeaponTypePresetsPath(a_presetName);
	if (!std::filesystem::exists(presetPath)) {
		logger::warn("Preset not found: {}", presetPath.string());
		return;
	}
	
	// Clear current weapon type offsets (but keep specific weapon offsets)
	{
		std::unique_lock lock(offsetMutex);
		weaponTypeOffsets.clear();
		
		// Reinitialize default offsets for all weapon types
		for (const auto& info : g_weaponTypes) {
			StanceOffsetKey key{ info.type, Stance::Neutral };
			weaponTypeOffsets[key] = WeaponOffset{};
		}
	}
	
	// Update active preset name
	settings->activePreset = a_presetName;
	settings->Save();
	
	// Load the new preset
	LoadWeaponTypePresets();
	
	logger::info("Switched to preset: {}", a_presetName);
}

void WeaponAdjustManager::SavePresetAs(const std::string& a_presetName)
{
	auto* settings = Settings::GetSingleton();
	
	// Update active preset name
	std::string oldPreset = settings->activePreset;
	settings->activePreset = a_presetName;
	
	// Save to the new preset file
	SaveWeaponTypePresets();
	
	// Save settings to persist the new active preset
	settings->Save();
	
	logger::info("Saved preset as: {} (was: {})", a_presetName, oldPreset);
}

std::filesystem::path WeaponAdjustManager::GetSpecificWeaponPresetPath(const std::string& a_editorID) const
{
	// Sanitize EditorID for filename
	std::string filename = a_editorID;
	for (char& c : filename) {
		if (c == '\\' || c == '/' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
			c = '_';
		}
	}
	return GetPresetFolderPath() / "Weapons" / (filename + ".json");
}

void WeaponAdjustManager::EnsurePresetFolderExists()
{
	auto path = GetPresetFolderPath();
	if (!std::filesystem::exists(path)) {
		std::filesystem::create_directories(path);
		logger::info("Created preset folder: {}", path.string());
	}
	
	auto weaponsPath = path / "Weapons";
	if (!std::filesystem::exists(weaponsPath)) {
		std::filesystem::create_directories(weaponsPath);
	}
}

void WeaponAdjustManager::SaveWeaponTypePresets()
{
	EnsurePresetFolderExists();
	
	json j;
	
	std::shared_lock lock(offsetMutex);
	
	// Save standard weapon type offsets
	for (const auto& [key, offset] : weaponTypeOffsets) {
		if (offset.HasOffset()) {
			const char* typeName = GetWeaponTypeName(key.type);
			const char* stanceName = GetStanceName(key.stance);
			// Include variant suffix in key for sneak/jump/sprint variants
			std::string fullKey = std::string(typeName) + "_" + stanceName;
			if (key.variant == OffsetVariant::Sneak) {
				fullKey += "_Sneak";
			} else if (key.variant == OffsetVariant::NormalJump) {
				fullKey += "_NormalJump";
			} else if (key.variant == OffsetVariant::SneakJump) {
				fullKey += "_SneakJump";
			} else if (key.variant == OffsetVariant::Sprint) {
				fullKey += "_Sprint";
			}
			j[fullKey] = offset;
			j[fullKey]["weaponType"] = typeName;
			j[fullKey]["stance"] = stanceName;
			j[fullKey]["variant"] = static_cast<int>(key.variant);
			j[fullKey]["isCustomType"] = false;
			// Legacy compatibility
			j[fullKey]["isSneaking"] = (key.variant == OffsetVariant::Sneak || key.variant == OffsetVariant::SneakJump);
		}
	}
	
	// Save custom weapon type offsets (always save, even with all zeros - they override base type)
	for (const auto& [key, offset] : customWeaponTypeOffsets) {
		const char* stanceName = GetStanceName(key.stance);
		// Key format: CustomTypeName_Stance[_Variant]
		std::string fullKey = key.customTypeName + "_" + stanceName;
		if (key.variant == OffsetVariant::Sneak) {
			fullKey += "_Sneak";
		} else if (key.variant == OffsetVariant::NormalJump) {
			fullKey += "_NormalJump";
		} else if (key.variant == OffsetVariant::SneakJump) {
			fullKey += "_SneakJump";
		} else if (key.variant == OffsetVariant::Sprint) {
			fullKey += "_Sprint";
		}
		j[fullKey] = offset;
		j[fullKey]["customTypeName"] = key.customTypeName;
		j[fullKey]["stance"] = stanceName;
		j[fullKey]["variant"] = static_cast<int>(key.variant);
		j[fullKey]["isCustomType"] = true;
	}
	
	lock.unlock();
	
	auto path = GetWeaponTypePresetsPath();
	std::ofstream file(path);
	if (file.is_open()) {
		file << j.dump(4);
		file.close();
		logger::info("Saved weapon type presets to: {}", path.string());
		isDirty = false;
	} else {
		logger::error("Failed to save weapon type presets to: {}", path.string());
	}
}

void WeaponAdjustManager::SaveSingleWeaponTypePreset(RE::WEAPON_TYPE a_type)
{
	EnsurePresetFolderExists();
	
	auto path = GetWeaponTypePresetsPath();
	
	// Load existing file first
	json j;
	if (std::filesystem::exists(path)) {
		std::ifstream infile(path);
		if (infile.is_open()) {
			try {
				infile >> j;
			} catch (...) {
				// File was invalid, start fresh
				j = json::object();
			}
			infile.close();
		}
	}
	
	// Update just the entries for this weapon type (all stances and variants)
	std::shared_lock lock(offsetMutex);
	for (const auto& [key, offset] : weaponTypeOffsets) {
		if (key.type == a_type) {
			const char* typeName = GetWeaponTypeName(key.type);
			const char* stanceName = GetStanceName(key.stance);
			std::string fullKey = std::string(typeName) + "_" + stanceName;
			if (key.variant == OffsetVariant::Sneak) {
				fullKey += "_Sneak";
			} else if (key.variant == OffsetVariant::NormalJump) {
				fullKey += "_NormalJump";
			} else if (key.variant == OffsetVariant::SneakJump) {
				fullKey += "_SneakJump";
			} else if (key.variant == OffsetVariant::Sprint) {
				fullKey += "_Sprint";
			}
			
			if (offset.HasOffset()) {
				j[fullKey] = offset;
				j[fullKey]["weaponType"] = typeName;
				j[fullKey]["stance"] = stanceName;
				j[fullKey]["variant"] = static_cast<int>(key.variant);
				j[fullKey]["isSneaking"] = (key.variant == OffsetVariant::Sneak || key.variant == OffsetVariant::SneakJump); // Legacy
			} else {
				// Remove entry if offset is empty
				j.erase(fullKey);
			}
		}
	}
	lock.unlock();
	
	// Write back to file
	std::ofstream file(path);
	if (file.is_open()) {
		file << j.dump(4);
		file.close();
		logger::info("Saved {} preset to: {}", GetWeaponTypeName(a_type), path.string());
	} else {
		logger::error("Failed to save {} preset to: {}", GetWeaponTypeName(a_type), path.string());
	}
}

void WeaponAdjustManager::LoadWeaponTypePresets()
{
	auto path = GetWeaponTypePresetsPath();
	if (!std::filesystem::exists(path)) {
		return;
	}
	
	std::ifstream file(path);
	if (!file.is_open()) {
		logger::warn("Could not open weapon type presets: {}", path.string());
		return;
	}
	
	// Build a set of valid custom type names from loaded mappings
	std::set<std::string> validCustomTypes;
	for (const auto& mapping : customWeaponMappings) {
		validCustomTypes.insert(mapping.displayName);
	}
	
	// Track if any entries need migration (missing new fields)
	bool needsMigration = false;
	
	try {
		json j;
		file >> j;
		file.close();
		
		std::unique_lock lock(offsetMutex);
		
		for (auto& [key, value] : j.items()) {
			// Check if this entry needs migration
			if (WeaponOffsetNeedsMigration(value)) {
				needsMigration = true;
			}
			// Check if this is a custom weapon type
			bool isCustomType = value.contains("isCustomType") && value["isCustomType"].get<bool>();
			
			Stance stance = Stance::Neutral;
			if (value.contains("stance")) {
				std::string stanceName = value["stance"].get<std::string>();
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
			}
			
			// Read variant (new format) or sneak flag (legacy)
			OffsetVariant variant = OffsetVariant::Normal;
			if (value.contains("variant")) {
				variant = static_cast<OffsetVariant>(value["variant"].get<int>());
			} else if (key.find("_SneakJump") != std::string::npos) {
				variant = OffsetVariant::SneakJump;
			} else if (key.find("_NormalJump") != std::string::npos || key.find("_Jump") != std::string::npos) {
				variant = OffsetVariant::NormalJump;
			} else if (key.find("_Sprint") != std::string::npos) {
				variant = OffsetVariant::Sprint;
			} else if (key.find("_Sneak") != std::string::npos) {
				variant = OffsetVariant::Sneak;
			} else if (value.contains("isSneaking") && value["isSneaking"].get<bool>()) {
				variant = OffsetVariant::Sneak;
			}
			
			WeaponOffset loadedOffset = value.get<WeaponOffset>();
			
			if (isCustomType) {
				// Load custom weapon type offset
				if (!value.contains("customTypeName")) {
					logger::warn("Custom type entry missing customTypeName: {}", key);
					continue;
				}
				
				std::string customTypeName = value["customTypeName"].get<std::string>();
				
				// Only load if the mapping still exists
				if (validCustomTypes.find(customTypeName) == validCustomTypes.end()) {
					logger::debug("Skipping custom type '{}' - mapping no longer exists", customTypeName);
					continue;
				}
				
				CustomWeaponTypeOffsetKey offsetKey{ customTypeName, stance, variant };
				customWeaponTypeOffsets[offsetKey] = loadedOffset;
				
				const char* variantName = "";
				if (variant == OffsetVariant::Sneak) variantName = "/Sneak";
				else if (variant == OffsetVariant::NormalJump) variantName = "/NormalJump";
				else if (variant == OffsetVariant::SneakJump) variantName = "/SneakJump";
				else if (variant == OffsetVariant::Sprint) variantName = "/Sprint";
				
				logger::info("  Loaded custom {}/{}{}: pos=({:.1f},{:.1f},{:.1f})",
					customTypeName, GetStanceName(stance), variantName,
					loadedOffset.posX, loadedOffset.posY, loadedOffset.posZ);
			} else {
				// Load standard weapon type offset
				RE::WEAPON_TYPE weaponType = RE::WEAPON_TYPE::kHandToHandMelee;
				
				if (value.contains("weaponType")) {
					std::string typeName = value["weaponType"].get<std::string>();
					for (const auto& info : g_weaponTypes) {
						if (typeName == info.name) {
							weaponType = info.type;
							break;
						}
					}
				} else {
					// Legacy: try parsing from key alone
					for (const auto& info : g_weaponTypes) {
						if (key == info.name || key.find(std::string(info.name) + "_") == 0) {
							weaponType = info.type;
							break;
						}
					}
				}
				
				StanceOffsetKey offsetKey{ weaponType, stance, variant };
				weaponTypeOffsets[offsetKey] = loadedOffset;
				
				const char* variantName = "";
				if (variant == OffsetVariant::Sneak) variantName = "/Sneak";
				else if (variant == OffsetVariant::NormalJump) variantName = "/NormalJump";
				else if (variant == OffsetVariant::SneakJump) variantName = "/SneakJump";
				else if (variant == OffsetVariant::Sprint) variantName = "/Sprint";
				
				logger::info("  Loaded {}/{}{}: pos=({:.1f},{:.1f},{:.1f}), equipSpeed={:.1f}, holsterSpeed={:.1f}",
					GetWeaponTypeName(weaponType), GetStanceName(stance),
					variantName,
					loadedOffset.posX, loadedOffset.posY, loadedOffset.posZ,
					loadedOffset.blend.equipBlendSpeed, loadedOffset.blend.holsterBlendSpeed);
			}
		}
		
		lock.unlock();
		
		logger::info("Loaded weapon type presets from: {}", path.string());
		
		// If any entries were missing new fields, re-save to include all current values
		if (needsMigration) {
			logger::info("Preset needs migration - re-saving to include new fields");
			SaveWeaponTypePresets();
		}
	} catch (const std::exception& e) {
		logger::error("Error loading weapon type presets: {}", e.what());
	}
}

void WeaponAdjustManager::SaveSpecificWeaponPreset(const std::string& a_editorID)
{
	EnsurePresetFolderExists();
	
	json j;
	j["editorID"] = a_editorID;
	j["stances"] = json::object();          // Normal variants
	j["sneakStances"] = json::object();     // Sneak variants
	j["normalJumpStances"] = json::object();  // Normal jump variants
	j["sneakJumpStances"] = json::object();   // Sneak jump variants
	j["sprintStances"] = json::object();      // Sprint variants
	
	std::shared_lock lock(offsetMutex);
	
	// Save all stance variations for this weapon (all 5 variants)
	for (int s = 0; s < static_cast<int>(Stance::COUNT); ++s) {
		Stance stance = static_cast<Stance>(s);
		
		// Normal offset (grounded, not sneaking)
		SpecificWeaponStanceKey normalKey{ a_editorID, stance, OffsetVariant::Normal };
		auto it = specificWeaponOffsets.find(normalKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			j["stances"][GetStanceName(stance)] = it->second;
		}
		
		// Sneak offset (grounded, sneaking)
		SpecificWeaponStanceKey sneakKey{ a_editorID, stance, OffsetVariant::Sneak };
		it = specificWeaponOffsets.find(sneakKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			j["sneakStances"][GetStanceName(stance)] = it->second;
		}
		
		// NormalJump offset (jumping, not sneaking)
		SpecificWeaponStanceKey normalJumpKey{ a_editorID, stance, OffsetVariant::NormalJump };
		it = specificWeaponOffsets.find(normalJumpKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			j["normalJumpStances"][GetStanceName(stance)] = it->second;
		}
		
		// SneakJump offset (jumping, sneaking)
		SpecificWeaponStanceKey sneakJumpKey{ a_editorID, stance, OffsetVariant::SneakJump };
		it = specificWeaponOffsets.find(sneakJumpKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			j["sneakJumpStances"][GetStanceName(stance)] = it->second;
		}
		
		// Sprint offset (sprinting)
		SpecificWeaponStanceKey sprintKey{ a_editorID, stance, OffsetVariant::Sprint };
		it = specificWeaponOffsets.find(sprintKey);
		if (it != specificWeaponOffsets.end() && it->second.HasOffset()) {
			j["sprintStances"][GetStanceName(stance)] = it->second;
		}
	}
	
	lock.unlock();
	
	auto path = GetSpecificWeaponPresetPath(a_editorID);
	std::ofstream file(path);
	if (file.is_open()) {
		file << j.dump(4);
		file.close();
		logger::info("Saved specific weapon preset: {}", path.string());
	} else {
		logger::error("Failed to save specific weapon preset: {}", path.string());
	}
}

void WeaponAdjustManager::LoadSpecificWeaponPreset(const std::string& a_editorID)
{
	auto path = GetSpecificWeaponPresetPath(a_editorID);
	if (!std::filesystem::exists(path)) {
		return;
	}
	
	std::ifstream file(path);
	if (!file.is_open()) {
		return;
	}
	
	// Track if any entries need migration (missing new fields)
	bool needsMigration = false;
	
	try {
		json j;
		file >> j;
		file.close();
		
		std::string editorID = a_editorID;
		if (j.contains("editorID")) {
			editorID = j["editorID"].get<std::string>();
		}
		
		std::unique_lock lock(offsetMutex);
		
		// Load stance-specific offsets (normal)
		if (j.contains("stances")) {
			for (auto& [stanceName, offsetJson] : j["stances"].items()) {
				if (WeaponOffsetNeedsMigration(offsetJson)) {
					needsMigration = true;
				}
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::Normal };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		} else {
			// Legacy format: single offset for neutral stance
			if (WeaponOffsetNeedsMigration(j)) {
				needsMigration = true;
			}
			SpecificWeaponStanceKey key{ editorID, Stance::Neutral, OffsetVariant::Normal };
			specificWeaponOffsets[key] = j.get<WeaponOffset>();
		}
		
		// Load sneak stance offsets
		if (j.contains("sneakStances")) {
			for (auto& [stanceName, offsetJson] : j["sneakStances"].items()) {
				if (WeaponOffsetNeedsMigration(offsetJson)) {
					needsMigration = true;
				}
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::Sneak };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		}
		
		// Load normalJump stance offsets (new format)
		if (j.contains("normalJumpStances")) {
			for (auto& [stanceName, offsetJson] : j["normalJumpStances"].items()) {
				if (WeaponOffsetNeedsMigration(offsetJson)) {
					needsMigration = true;
				}
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::NormalJump };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		}
		// Legacy: old "jumpStances" was just normal jump
		else if (j.contains("jumpStances")) {
			for (auto& [stanceName, offsetJson] : j["jumpStances"].items()) {
				needsMigration = true;  // Legacy format always needs migration
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::NormalJump };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		}
		
		// Load sneakJump stance offsets
		if (j.contains("sneakJumpStances")) {
			for (auto& [stanceName, offsetJson] : j["sneakJumpStances"].items()) {
				if (WeaponOffsetNeedsMigration(offsetJson)) {
					needsMigration = true;
				}
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::SneakJump };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		}
		
		// Load sprint stance offsets
		if (j.contains("sprintStances")) {
			for (auto& [stanceName, offsetJson] : j["sprintStances"].items()) {
				if (WeaponOffsetNeedsMigration(offsetJson)) {
					needsMigration = true;
				}
				
				Stance stance = Stance::Neutral;
				if (stanceName == "Low") stance = Stance::Low;
				else if (stanceName == "Mid") stance = Stance::Mid;
				else if (stanceName == "High") stance = Stance::High;
				
				SpecificWeaponStanceKey key{ editorID, stance, OffsetVariant::Sprint };
				specificWeaponOffsets[key] = offsetJson.get<WeaponOffset>();
			}
		}
		
		lock.unlock();
		
		logger::info("Loaded specific weapon preset: {}", editorID);
		
		// If any entries were missing new fields, re-save to include all current values
		if (needsMigration) {
			logger::info("Specific weapon preset '{}' needs migration - re-saving to include new fields", editorID);
			SaveSpecificWeaponPreset(editorID);
		}
	} catch (const std::exception& e) {
		logger::error("Error loading specific weapon preset {}: {}", a_editorID, e.what());
	}
}

void WeaponAdjustManager::LoadAllPresets()
{
	// Load weapon type presets
	LoadWeaponTypePresets();
	
	// Load all specific weapon presets from the Weapons folder
	auto weaponsPath = GetPresetFolderPath() / "Weapons";
	if (!std::filesystem::exists(weaponsPath)) {
		return;
	}
	
	for (const auto& entry : std::filesystem::directory_iterator(weaponsPath)) {
		if (entry.is_regular_file() && entry.path().extension() == ".json") {
			std::string editorID = entry.path().stem().string();
			LoadSpecificWeaponPreset(editorID);
		}
	}
}

std::vector<std::string> WeaponAdjustManager::GetSavedSpecificWeaponPresets() const
{
	std::vector<std::string> presets;
	
	auto weaponsPath = GetPresetFolderPath() / "Weapons";
	if (!std::filesystem::exists(weaponsPath)) {
		return presets;
	}
	
	for (const auto& entry : std::filesystem::directory_iterator(weaponsPath)) {
		if (entry.is_regular_file() && entry.path().extension() == ".json") {
			presets.push_back(entry.path().stem().string());
		}
	}
	
	return presets;
}

