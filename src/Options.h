#pragma once

namespace NLB::Options
{

	namespace Defaults
	{
		inline constexpr bool  ignoreLimits = false;
		inline constexpr float maxSurcharge = 0.5f;
		inline constexpr float maxDiscount = 0.15f;
	}

	inline bool ignoreLimits = Defaults::ignoreLimits;

	inline float maxSurcharge = Defaults::maxSurcharge;

	inline float maxDiscount = Defaults::maxDiscount;

	// TODO: Use fMinBuyMult instead of this option.
	inline float parityBaseline = 1.0f;  // Baseline that offsets whole "fair" formula. This is the multiplier to be used when both partiers have the same skill.

	/// Reads options from the INI. Missing values keep their defaults.
	void Load();

	/// Writes options to the INI. Only values that differ from defaults are stored.
	void Save();
}

namespace NLB::Settings
{
	// These are main settings that control overall range of barter multipliers
	inline float fBarterMin() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fBarterMin")) {
			return setting->data.f;
		}
		return 2.0f;
	}

	inline float fBarterMax() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fBarterMax")) {
			return setting->data.f;
		}
		return 3.3f;
	}

	// These were used to clamp multipliers before applying perks
	inline float fBarterBuyMin() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fBarterBuyMin")) {
			return setting->data.f;
		}
		return 1.05f;
	}

	inline float fBarterSellMax() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fBarterSellMax")) {
			return setting->data.f;
		}
		return 0.95f;
	}

	// These were used to clamp multipliers after applied perks
	inline float fMinBuyMult() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fMinBuyMult")) {
			return setting->data.f;
		}
		return 1.05f;
	}

	inline float fMaxSellMult() {
		auto settings = RE::GameSettingCollection::GetSingleton();
		if (auto setting = settings->GetSetting("fMaxSellMult")) {
			return setting->data.f;
		}
		return 1.0f;
	}
}
