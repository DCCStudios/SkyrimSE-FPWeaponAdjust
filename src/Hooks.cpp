#include "Hooks.h"
#include "WeaponAdjust.h"
#include "Settings.h"

namespace Hooks
{
	// Main update hook - applies weapon offsets
	// Uses the same hook point as FP Inertia (RELOCATION_ID 35565/36564 at offset 0x748/0xC26)
	// The hooks will chain properly - both call the original function, then do their work
	// Our static offsets are applied, then FP Inertia's spring offsets are added on top
	namespace MainUpdateHook
	{
		void OnUpdate()
		{
			// Check if game is paused (console, menus, etc.)
			auto* ui = RE::UI::GetSingleton();
			bool isPaused = ui && (ui->GameIsPaused() || ui->numPausesGame > 0);
			
			// Track pause state to reset timing on resume
			static bool wasPaused = false;
			static auto lastUpdateTime = std::chrono::steady_clock::now();
			
			if (isPaused) {
				// When paused, still apply offsets but with zero delta
				// This keeps the viewmodel in its current position instead of snapping back
				wasPaused = true;
				WeaponAdjustManager::GetSingleton()->ApplyOffsets(0.0f);
				return;
			}
			
			// If we just resumed from pause, reset timing to avoid delta spike
			if (wasPaused) {
				lastUpdateTime = std::chrono::steady_clock::now();
				wasPaused = false;
				// Apply with zero delta for this frame to stabilize
				WeaponAdjustManager::GetSingleton()->ApplyOffsets(0.0f);
				return;
			}
			
			// Calculate delta time
			auto currentTime = std::chrono::steady_clock::now();
			float timeSinceLastUpdate = std::chrono::duration<float>(currentTime - lastUpdateTime).count();
			
			// Rate limit to prevent frame gen issues (same as FP Inertia)
			constexpr float MIN_UPDATE_INTERVAL = 0.005f;
			if (timeSinceLastUpdate < MIN_UPDATE_INTERVAL) {
				return;
			}
			
			// Cap delta time to prevent physics explosions
			// If delta is too large (e.g., from a freeze), apply with zero delta
			constexpr float MAX_DELTA = 0.1f;  // 100ms max
			if (timeSinceLastUpdate > MAX_DELTA) {
				// Something's wrong (freeze, alt-tab, etc.) - reset timing
				lastUpdateTime = currentTime;
				WeaponAdjustManager::GetSingleton()->ApplyOffsets(0.0f);
				return;
			}
			
			float delta = std::clamp(timeSinceLastUpdate, MIN_UPDATE_INTERVAL, MAX_DELTA);
			lastUpdateTime = currentTime;
			
			// Apply weapon adjustments
			WeaponAdjustManager::GetSingleton()->ApplyOffsets(delta);
		}
		
		static REL::Relocation<decltype(OnUpdate)> _originalUpdate;
		
		void UpdateHook()
		{
			// Call original first - ensures game state is updated before we modify it
			_originalUpdate();
			
			// Apply our offsets
			OnUpdate();
		}
		
		void Install()
		{
			auto& trampoline = SKSE::GetTrampoline();
			
			// Use the SAME hook point as FP Inertia for proper chaining
			REL::Relocation<std::uintptr_t> hook{ RELOCATION_ID(35565, 36564) };
			
			logger::info("FPWeaponAdjust: Hook address base: {:X}", hook.address());
			logger::info("FPWeaponAdjust: Using offset SE=0x748, AE=0xC26 (same as FP Inertia)");
			
			_originalUpdate = trampoline.write_call<5>(
				hook.address() + RELOCATION_OFFSET(0x748, 0xC26), 
				UpdateHook
			);
			
			logger::info("FPWeaponAdjust: Main update hook installed successfully");
		}
	}
	
	void Install()
	{
		SKSE::AllocTrampoline(64);
		
		MainUpdateHook::Install();
		
		logger::info("FPWeaponAdjust: All hooks installed");
	}
}

