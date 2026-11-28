#include "Options.h"

namespace NLB::Options
{
	namespace
	{
		constexpr auto path = L"Data\\SKSE\\Plugins\\NPCsLearnToBarter.ini";
		constexpr auto section = "General";

		void LoadFraction(CSimpleIniA& ini, const char* key, float& value) {
			clib_util::ini::get_value(ini, value, section, key);
			if (const auto clamped = std::clamp(value, 0.0f, 1.0f); clamped != value) {
				logger::warn("{} must be between 0 and 1, but got {}. Using {} instead.", key, value, clamped);
				value = clamped;
			}
		}

		void SaveBool(CSimpleIniA& ini, const char* key, bool value, bool defaultValue) {
			if (value != defaultValue) {
				ini.SetBoolValue(section, key, value);
			} else {
				ini.Delete(section, key, true);
			}
		}

		void SaveFloat(CSimpleIniA& ini, const char* key, float value, float defaultValue) {
			if (value != defaultValue) {
				ini.SetValue(section, key, std::format("{}", value).c_str());
			} else {
				ini.Delete(section, key, true);
			}
		}
	}

	void Load() {
		logger::info("{:*^40}", "OPTIONS");

		CSimpleIniA ini{};
		ini.SetUnicode();
		if (ini.LoadFile(path) >= 0) {
			clib_util::ini::get_value(ini, ignoreLimits, section, "bIgnoreLimits");
			LoadFraction(ini, "fMaxSurcharge", maxSurcharge);
			LoadFraction(ini, "fMaxDiscount", maxDiscount);
		} else {
			logger::info(R"(Data\SKSE\Plugins\NPCsLearnToBarter.ini not found. Default options will be used.)");
		}

		logger::info("Ignore limits: {}", ignoreLimits);
		logger::info("Max surcharge: {}", maxSurcharge);
		logger::info("Max discount: {}", maxDiscount);
		logger::info("{:*^40}", "");
	}

	void Save() {
		CSimpleIniA ini{};
		ini.SetUnicode();
		// Keeps comments and unknown keys of the existing file. It's fine if there is no file yet.
		ini.LoadFile(path);

		SaveBool(ini, "bIgnoreLimits", ignoreLimits, Defaults::ignoreLimits);
		SaveFloat(ini, "fMaxSurcharge", maxSurcharge, Defaults::maxSurcharge);
		SaveFloat(ini, "fMaxDiscount", maxDiscount, Defaults::maxDiscount);

		if (ini.SaveFile(path) < 0) {
			logger::error(R"(Failed to save Data\SKSE\Plugins\NPCsLearnToBarter.ini)");
		}
	}
}
