#include "MCPMenu.h"
#include "Options.h"

#include <SKSEMCP/SKSEMenuFramework.hpp>

namespace NLB::Menu
{
	namespace
	{
		using namespace ImGuiMCP;

		void Tooltip(const char* text) {
			if (IsItemHovered()) {
				BeginTooltip();
				PushTextWrapPos(GetFontSize() * 35.0f);
				TextUnformatted(text);
				PopTextWrapPos();
				EndTooltip();
			}
		}

		/// Slider that shows a [0; 1] fraction as percents.
		void PercentSetting(const char* label, float& value, float defaultValue, const char* tooltip) {
			PushID(label);

			float percent = value * 100.0f;
			SetNextItemWidth(GetFontSize() * 15.0f);
			if (SliderFloat(label, &percent, 0.0f, 100.0f, "%.0f%%", ImGuiSliderFlags_AlwaysClamp)) {
				value = percent / 100.0f;
			}
			// Save once editing is finished, rather than on every frame of dragging.
			if (IsItemDeactivatedAfterEdit()) {
				Options::Save();
			}
			Tooltip(tooltip);

			SameLine();
			if (SmallButton("Reset")) {
				value = defaultValue;
				Options::Save();
			}
			Tooltip("Restore the default value.");

			PopID();
		}

		void __stdcall RenderSettings() {
			if (Checkbox("Ignore price limits", &Options::ignoreLimits)) {
				Options::Save();
			}
			Tooltip("Lets prices go beyond the limits set by the game settings fBarterBuyMin, fBarterSellMax, fMinBuyMult and fMaxSellMult.");

			Spacing();
			Separator();
			Spacing();

			// The formula used when fBarterMin is below 1 doesn't use these options.
			const bool unused = Settings::fBarterMin() < 1.0f;
			if (unused) {
				TextWrapped("The options below have no effect while fBarterMin is lower than 1.");
				BeginDisabled();
			}

			PercentSetting("Max surcharge", Options::maxSurcharge, Options::Defaults::maxSurcharge,
				"How much the difference in Speech can raise or lower fBarterMax, which mostly defines prices for a player with low Speech.");
			PercentSetting("Max discount", Options::maxDiscount, Options::Defaults::maxDiscount,
				"How much the difference in Speech can raise or lower fBarterMin, which mostly defines prices for a player with high Speech.");

			if (unused) {
				EndDisabled();
			}

			Spacing();
			TextDisabled("Changes apply the next time you open the barter menu.");
		}
	}

	void Register() {
		if (!SKSEMenuFramework::IsInstalled()) {
			logger::info("SKSE Menu Framework is not installed. In-game settings menu is not available.");
			return;
		}

		SKSEMenuFramework::SetSection("NPCs Learn to Barter");
		SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);

		logger::info("Registered in-game settings menu.");
	}
}
