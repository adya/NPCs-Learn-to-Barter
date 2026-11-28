#include "Hooks.h"
#include "MCPMenu.h"
#include "Options.h"

// ReSharper disable once CppParameterMayBeConstPtrOrRef
void MessageHandler(SKSE::MessagingInterface::Message* a_message) {
	switch (a_message->type) {
	case SKSE::MessagingInterface::kPostLoad:
		NLB::Options::Load();
		NLB::Install();
		break;
	case SKSE::MessagingInterface::kDataLoaded:
		NLB::Menu::Register();
		break;
	default:
		break;
	}
}

SKSE_EXPORT constinit auto SKSEPlugin_Version = []() {
	SKSE::PluginVersionData v;
	v.PluginVersion({ Version::MAJOR, Version::MINOR, Version::PATCH });
	v.PluginName(Version::PROJECT);
	v.AuthorName("sasnikol");
	v.UsesAddressLibrary();
	v.UsesUpdatedStructs();
	v.CompatibleVersions({ SKSE::RUNTIME_SSE_LATEST, SKSE::RUNTIME_LATEST_VR });

	return v;
}();

SKSE_EXPORT bool SKSEPlugin_Query(SKSE::QueryInterface*, SKSE::PluginInfo* a_info) {
	a_info->infoVersion = SKSE::PluginInfo::kVersion;
	a_info->name = SKSEPlugin_Version.pluginName;
	a_info->version = SKSEPlugin_Version.pluginVersion;
	return true;
}

SKSE_EXPORT bool SKSEPlugin_Load(const SKSE::LoadInterface* a_skse) {
	SKSE::Init(a_skse, { .logLevel = spdlog::level::info, .logPattern = "[%H:%M:%S] %v" });

	logger::info("{} v{}", Version::PROJECT, Version::NAME);

	if (a_skse->IsEditor()) {
		logger::critical("Loaded in editor, marking as incompatible"sv);
		return false;
	}

	logger::info("Game version : {}", a_skse->RuntimeVersion().string());

	// Each of the 3 write_call<5> hooks needs 14 bytes.
	SKSE::AllocTrampoline(14 * 3);

	SKSE::GetMessagingInterface()->RegisterListener(MessageHandler);

	return true;
}
