#include "Hooks.h"
#include "WeaponAdjust.h"
#include "Settings.h"
#include "Menu.h"

namespace Hooks
{
	// ============================================================================
	// TWO-HOOK ARCHITECTURE FOR FRAME GENERATION COMPATIBILITY
	// ============================================================================
	// Hook 1 (MainUpdateHook): Runs early in the frame - calculates blend factors and caches transform
	// Hook 2 (UpdateFirstPersonHook): Runs AFTER game animations - applies cached transform to skeleton
	//
	// This separation is CRITICAL for frame generation compatibility:
	// - Frame gen technologies (DLSS 3, FSR 3) capture camera/transform data
	// - If we apply transforms before animations, they get overwritten
	// - If we apply at wrong timing, we get "ghosting" artifacts
	// - By applying AFTER animations in UpdateFirstPerson, our changes persist correctly
	// ============================================================================
	
	// Hook 1: Main update loop - calculate blend factors and cache transform (NO skeleton modification)
	namespace MainUpdateHook
	{
		void OnUpdate()
		{
			// Check if game is paused (console, menus, etc.)
			auto* ui = RE::UI::GetSingleton();
			bool isPaused = ui && (ui->GameIsPaused() || ui->numPausesGame > 0);
			bool skseMenuOpen = Menu::IsSKSEMenuFrameworkMenuOpen();
			
			// Track pause state to reset timing on resume
			static bool wasPaused = false;
			static auto lastUpdateTime = std::chrono::steady_clock::now();
			
			if (isPaused && !skseMenuOpen) {
				// When paused (and SKSE Menu Framework is NOT open), freeze with zero delta.
				// When SKSE Menu Framework IS open, fall through to normal calculation
				// so live slider updates are reflected immediately.
				wasPaused = true;
				WeaponAdjustManager::GetSingleton()->CalculateOffsets(0.0f);
				return;
			}
			
			// If we just resumed from pause, reset timing to avoid delta spike
			if (wasPaused && !isPaused) {
				lastUpdateTime = std::chrono::steady_clock::now();
				wasPaused = false;
				WeaponAdjustManager::GetSingleton()->CalculateOffsets(0.0f);
				return;
			}
			
			wasPaused = isPaused;
			
			// Calculate delta time
			auto currentTime = std::chrono::steady_clock::now();
			float timeSinceLastUpdate = std::chrono::duration<float>(currentTime - lastUpdateTime).count();
			
			// Rate limit to prevent frame gen issues (200fps cap)
			constexpr float MIN_UPDATE_INTERVAL = 0.005f;
			if (timeSinceLastUpdate < MIN_UPDATE_INTERVAL) {
				return;
			}
			
			// Cap delta time to prevent physics explosions
			// If delta is too large (e.g., from a freeze), calculate with zero delta
			constexpr float MAX_DELTA = 0.1f;  // 100ms max
			if (timeSinceLastUpdate > MAX_DELTA) {
				// Something's wrong (freeze, alt-tab, etc.) - reset timing
				lastUpdateTime = currentTime;
				WeaponAdjustManager::GetSingleton()->CalculateOffsets(0.0f);
				return;
			}
			
			float delta = std::clamp(timeSinceLastUpdate, MIN_UPDATE_INTERVAL, MAX_DELTA);
			lastUpdateTime = currentTime;
			
			// Calculate blend factors and cache transform (NO skeleton modification here)
			WeaponAdjustManager::GetSingleton()->CalculateOffsets(delta);
		}
		
		static REL::Relocation<decltype(OnUpdate)> _originalUpdate;
		
		void UpdateHook()
		{
			// Call original first - ensures game state is updated before we calculate
			_originalUpdate();
			
			// Calculate offsets (stores result in cached transform)
			OnUpdate();
		}
		
		void Install()
		{
			auto& trampoline = SKSE::GetTrampoline();
			
			// Hook point for main update (same as FP Inertia for proper chaining)
			REL::Relocation<std::uintptr_t> hook{ RELOCATION_ID(35565, 36564) };
			
			logger::info("FPWeaponAdjust: MainUpdateHook address base: {:X}", hook.address());
			logger::info("FPWeaponAdjust: Using offset SE=0x748, AE=0xC26");
			
			_originalUpdate = trampoline.write_call<5>(
				hook.address() + RELOCATION_OFFSET(0x748, 0xC26), 
				UpdateHook
			);
			
			logger::info("FPWeaponAdjust: MainUpdateHook installed successfully");
		}
	}
	
	// Hook 2: UpdateFirstPerson - apply cached transform AFTER game animations
	// This is the same hook point used by ImprovedCameraSE-NG
	// It runs AFTER the game's animation system, so our modifications persist
	namespace UpdateFirstPersonHook
	{
		using UpdateFunc = void(RE::NiAVObject*, RE::NiUpdateData*);
		static REL::Relocation<UpdateFunc> _originalFunc;
		
		void OnFirstPersonUpdate(RE::NiAVObject* a_fpObject, RE::NiUpdateData* a_updateData)
		{
			// Call original first - runs game's animation update
			_originalFunc(a_fpObject, a_updateData);
			
			// Now apply our cached transform AFTER animations have run
			// This is frame-gen safe because animations won't overwrite our changes
			auto* manager = WeaponAdjustManager::GetSingleton();
			if (manager) {
				manager->ApplyDeferredTransform();
			}
		}
		
		void Install()
		{
			auto& trampoline = SKSE::GetTrampoline();
			
			// UpdateFirstPerson hook location - runs after animation update
			// This is the key timing for frame generation compatibility
			// REL::RelocationID(39446, 40522) + 0xD7
			REL::Relocation<std::uintptr_t> hook{ RELOCATION_ID(39446, 40522) };
			auto hookAddr = hook.address() + 0xD7;
			
			logger::info("FPWeaponAdjust: UpdateFirstPersonHook address: {:X}", hookAddr);
			
			_originalFunc = trampoline.write_call<5>(hookAddr, OnFirstPersonUpdate);
			
			logger::info("FPWeaponAdjust: UpdateFirstPersonHook installed successfully (frame-gen safe)");
		}
	}
	
	void Install()
	{
		// Allocate enough trampoline space for both hooks
		SKSE::AllocTrampoline(128);
		
		// Install both hooks
		MainUpdateHook::Install();
		UpdateFirstPersonHook::Install();
		
		logger::info("FPWeaponAdjust: Two-hook architecture installed (frame-gen compatible)");
	}
}

