#include "Hooks.h"
#include "Settings.h"
#include "WeaponAdjust.h"
#include "Menu.h"
#include <filesystem>

namespace Plugin
{
	using namespace std::literals;
	inline constexpr REL::Version VERSION{ 1, 0, 0, 0 };
	inline constexpr auto NAME = "FPWeaponAdjust"sv;
}

namespace
{
	void InitializeLog()
	{
		auto path = logger::log_directory();
		if (!path) {
			stl::report_and_fail("Failed to find standard logging directory"sv);
		}

		*path /= fmt::format("{}.log"sv, Plugin::NAME);
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);

		const auto level = spdlog::level::info;

		auto log = std::make_shared<spdlog::logger>("global log"s, std::move(sink));
		log->set_level(level);
		log->flush_on(level);

		spdlog::set_default_logger(std::move(log));
		spdlog::set_pattern("[%H:%M:%S:%e] %v"s);
	}
}

void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
	switch (a_msg->type) {
	case SKSE::MessagingInterface::kDataLoaded:
		{
			logger::info("Data loaded, initializing...");
			
			// Check for Native EditorID Fix (required for reliable EditorID lookups)
			auto* settings = Settings::GetSingleton();
			if (std::filesystem::exists("Data/SKSE/Plugins/NativeEditorIDFix.dll")) {
				logger::info("Native EditorID Fix detected - weapon EditorID lookups enabled");
				settings->nativeEditorIDFixInstalled = true;
			} else {
				logger::warn("Native EditorID Fix not found! Weapon-specific presets may use FormIDs instead of EditorIDs.");
				logger::warn("Install Native EditorID Fix from Nexus for better preset naming.");
				settings->nativeEditorIDFixInstalled = false;
			}
			
			settings->Load();
			WeaponAdjustManager::GetSingleton()->Init();
			Hooks::Install();
		}
		break;
		
	case SKSE::MessagingInterface::kPostLoadGame:
	case SKSE::MessagingInterface::kNewGame:
		{
			auto* manager = WeaponAdjustManager::GetSingleton();
			// Reload presets when game loads in case user modified files
			manager->LoadAllPresets();
			// Signal that a save has been loaded - now safe to initialize Stances NG
			manager->OnSaveLoaded();
		}
		break;
	}
}

extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Query(const SKSE::QueryInterface* a_skse, SKSE::PluginInfo* a_info)
{
	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->name = Plugin::NAME.data();
	a_info->version = Plugin::VERSION[0];

	if (a_skse->IsEditor()) {
		logger::critical("Loaded in editor, marking as incompatible"sv);
		return false;
	}

	const auto ver = a_skse->RuntimeVersion();
	if (ver < SKSE::RUNTIME_SSE_1_5_39) {
		logger::critical(FMT_STRING("Unsupported runtime version {}"), ver.string());
		return false;
	}

	return true;
}

extern "C" DLLEXPORT constinit auto SKSEPlugin_Version = []() {
	SKSE::PluginVersionData v;

	v.PluginVersion(Plugin::VERSION);
	v.PluginName(Plugin::NAME);
	v.AuthorName("User");

	v.UsesAddressLibrary(true);
	v.CompatibleVersions({ SKSE::RUNTIME_SSE_LATEST });
	v.HasNoStructUse(true);

	return v;
}();

extern "C" DLLEXPORT bool SKSEAPI SKSEPlugin_Load(const SKSE::LoadInterface* a_skse)
{
	InitializeLog();
	logger::info("{} v{}"sv, Plugin::NAME, Plugin::VERSION.string());

	SKSE::Init(a_skse);

	auto messaging = SKSE::GetMessagingInterface();
	if (!messaging->RegisterListener("SKSE", MessageHandler)) {
		logger::error("Failed to register messaging listener");
		return false;
	}
	
	// Register with SKSE Menu Framework (do this early, before kDataLoaded)
	Menu::Register();

	logger::info("Plugin loaded successfully");
	return true;
}

