#include "Hooks.h"
#include "Hooking.h"
#include "Options.h"

namespace NLB
{
	static RE::Actor* GetMerchant() {
		static REL::Relocation<RE::ActorHandle*> merchant{ REL::RelocationID(519283, 405823) };
		if (auto m = *merchant; m) {
			return m.get().get();
		}
		return nullptr;
	}

	/// Base for hooks inside the function that calculates barter multipliers.
	struct BarterMenuHook
	{
		static inline constexpr REL::VariantID relocation{ 50001, 50945, 0x87C000 };
	};

	struct CalculateBaseFactor : BarterMenuHook
	{
		static inline constexpr REL::VariantOffset offset{ 0x4E8, 0x7B3, 0x4EA };

		// call; mov [rsp+??], rsi (rdi in AE); lea rdx, [rsp+??]
		static inline constexpr VariantSignature<
			"E8 ?? ?? ?? ?? 48 89 74 24 68 48 8D 54 24 68",
			"E8 ?? ?? ?? ?? 48 89 7C 24 30 48 8D 54 24 30",
			"E8 ?? ?? ?? ?? 48 89 74 24 68 48 8D 54 24 68">
			signature{};

		static inline void pre_hook() { logger::debug("Installing skill-based scaling logic..."); }
		static inline void post_hook() { logger::info("🪝 Installed skill-based scaling logic"); }

		static void thunk(float clampedSpeech, float* buyMult, float* sellMult) {
			if (auto merchant = GetMerchant(); merchant) {
				logger::info("");
				logger::info("{:*^40}", "BARTER");
				logger::info("Merchant: {}", *merchant);

				const float merchantSpeech = merchant->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeech);
				const float playerSpeech = RE::PlayerCharacter::GetSingleton()->AsActorValueOwner()->GetActorValue(RE::ActorValue::kSpeech);

				logger::info("");
				logger::info("Merchant Speech: {}", merchantSpeech);
				logger::info("Player Speech: {}", playerSpeech);

				const float barterMin = Settings::fBarterMin();
				const float barterMax = Settings::fBarterMax();

				logger::info("");
				logger::info("fBarterMin: {}", barterMin);
				logger::info("fBarterMax: {}", barterMax);
#ifndef NDEBUG
				// To be able to quickly switch between vanilla and modded behavior in-game.
				if (Settings::fMinBuyMult() == 0.0f) {
					func(clampedSpeech, buyMult, sellMult);
					return;
				}
#endif
				if (barterMin >= 1.0f) {
					const float maxSurcharge = Options::maxSurcharge;
					const float maxDiscount = Options::maxDiscount;

					const float M1 = (1.0f - maxSurcharge) * barterMax;  // lowest BarterMax
					const float M2 = (1.0f + maxSurcharge) * barterMax;  // highest BarterMax
					const float m1 = (1.0f - maxDiscount) * barterMin;   // lowest BarterMin
					const float m2 = (1.0f + maxDiscount) * barterMin;   // highest BarterMin

					constexpr float D1 = -100.0f;  // Skill delta min
					constexpr float D2 = 100.0f;   // Skill delta max

					const float d = std::clamp(merchantSpeech - playerSpeech, 1.75f * D1, 1.75f * D2);

					const auto B1 = m1 + (d - D1) * (m2 - m1) / (D2 - D1);  // Scaled BarterMin
					const auto B2 = M1 + (d - D1) * (M2 - M1) / (D2 - D1);  // Scaled BarterMax

					logger::info("");
					logger::info("M1: {}", M1);
					logger::info("M2: {}", M2);
					logger::info("m1: {}", m1);
					logger::info("m2: {}", m2);
					logger::info("");
					logger::info("d: {}", d);
					logger::info("");
					logger::info("B1: {}", B1);
					logger::info("B2: {}", B2);

					*buyMult = B2 - (B2 - B1) * std::min(playerSpeech, 100.0f) * 0.01f;
					*sellMult = 1.0f / *buyMult;

					if (!Options::ignoreLimits) {
						*buyMult = std::max(*buyMult, Settings::fBarterBuyMin());
						*sellMult = std::min(*sellMult, Settings::fBarterSellMax());
					}
				} else {  // This uses "fair" formula where equal skills means that both parties get a baseline price (100% by default)

					const float M1 = barterMin;  // discountMax
					const float M2 = 1;          // equal
					const float M3 = barterMax;  // surchargeMax

					constexpr float D1 = -100.0f;  // Skill delta min
					constexpr float D2 = 0.0f;     // Skill delta max
					constexpr float D3 = 100.0f;   // Skill delta max

					const float d = merchantSpeech - playerSpeech;

					const float baseline = (Options::parityBaseline - 1.0f);  // Baseline that offsets whole formula

					logger::info("");
					logger::info("M1: {}", M1);
					logger::info("M2: {}", M2);
					logger::info("M3: {}", M3);
					logger::info("");
					logger::info("d: {}", d);

					if (d <= 0) {
						const float B1 = M1 + (d - D1) * (M2 - M1) / (D2 - D1);  // Scaled maxDiscount
						*buyMult = baseline + B1;
						*sellMult = baseline + 1.0f / B1;
					} else {
						const float B2 = M2 + (d - D2) * (M3 - M2) / (D3 - D2);  // Scaled maxSurcharge
						*buyMult = baseline + B2;
						*sellMult = baseline + 1.0f / B2;
					}
				}

				logger::info("{:-^40}", "");
			} else {
				func(clampedSpeech, buyMult, sellMult);
			}
		}

		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct ApplyPerkEntries_Buy : BarterMenuHook
	{
		static inline constexpr REL::VariantOffset offset{ 0x51C, 0x7EA, 0x51E };

		// Covers the call and all the code up to the end of buyMult clamping, which is patched in pre_hook.
		// The second call within it is the ApplyPerkEntries_Sell hook site, so its displacement is wildcarded.
		static inline constexpr VariantSignature<
			"E8 ?? ?? ?? ?? 4C 8D 4D 68 4C 8B C3 48 8B 15 ?? ?? ?? ?? B9 3C 00 00 00 E8 ?? ?? ?? ?? "
			"F3 0F 10 05 ?? ?? ?? ?? F3 0F 10 4D 70 0F 2F C1 77 03 0F 28 C1 "
			"0F 2F 05 ?? ?? ?? ?? 73 08 F3 0F 10 05 ?? ?? ?? ?? F3 0F 11 45 70",
			"E8 ?? ?? ?? ?? 4C 8D 8D 98 00 00 00 4C 8B C3 48 8B 15 ?? ?? ?? ?? B9 3C 00 00 00 E8 ?? ?? ?? ?? "
			"F3 0F 10 0D ?? ?? ?? ?? F3 0F 5F 8D A0 00 00 00 F3 0F 5F 0D ?? ?? ?? ?? F3 0F 11 8D A0 00 00 00",
			"E8 ?? ?? ?? ?? 4C 8D 4D 68 4C 8B C3 48 8B 15 ?? ?? ?? ?? B9 3C 00 00 00 E8 ?? ?? ?? ?? "
			"F3 0F 10 05 ?? ?? ?? ?? F3 0F 10 4D 70 0F 2F C1 77 03 0F 28 C1 "
			"0F 2F 05 ?? ?? ?? ?? 73 08 F3 0F 10 05 ?? ?? ?? ?? F3 0F 11 45 70">
			signature{};

		/// Disables min/maxing of buyMult.
		static void pre_hook() {
			logger::debug("Installing buying logic...");

			const auto base = relocation.address();

			if (REL::Module::IsAE()) {
				// maxss xmm1, [rbp+0A0h] (F3 0F 5F 8D A0 00 00 00)
				//                               vv
				// movss xmm1, [rbp+0A0h] (F3 0F 10 8D A0 00 00 00)
				REL::safe_fill(base + 0x814, 0x10, 1);

				// Erase this:
				// maxss xmm1, cs:gFloatOne (F3 0F 5F 0D ?? ?? ?? ??)
				REL::safe_fill(base + 0x81A, REL::NOP, 8);
			} else {
				// SE and VR don't use maxss instruction and instead do it with ifs, so disabling it is a bit more complicated.
				const auto clamp = base + REL::VariantOffset{ 0x539, 0, 0x53B }.offset();

				// Erase this:
				// movss   xmm0, cs:fMinBuyMult
				REL::safe_fill(clamp, REL::NOP, 8);

				// Erase these:
				// comiss  xmm0, xmm1     (0F 2F C1)
				// ja      short          (77 03)
				REL::safe_fill(clamp + 0xD, REL::NOP, 5);

				// Erase these:
				// comiss  xmm0, cs:fOne  (0F 2F 05 ?? ?? ?? ??)
				// jnb     short          (73 08)
				// movss   xmm0, cs:fOne  (F3 0F 10 05 ?? ?? ?? ??)
				REL::safe_fill(clamp + 0x15, REL::NOP, 0x11);

				// After the above, we should only have (where [rbp+112] is our buyMult):
				// movss   xmm1, [rbp+112]
				// movaps  xmm0, xmm1
			}
		}

		static inline void post_hook() { logger::info("🪝 Installed buying logic"); }

		static void thunk(RE::BGSEntryPoint::ENTRY_POINT ep, RE::Actor* player, RE::Actor* merchant, float* mult) {
			logger::info("Player Buy Mult: {}", *mult);
			func(ep, player, merchant, mult);
			logger::info("Player Buy Mult with Perks: {}", *mult);
#ifndef NDEBUG
			if (Settings::fMaxSellMult() == 0.0f) {
				logger::info("{:-^40}", "");
				return;
			}
#endif
			float sellMult = 1.0f;

			func(RE::BGSEntryPoint::ENTRY_POINT::kModSellPrices, merchant, player, &sellMult);
			logger::info("");
			logger::info("Merchant Sell Mult: {}", sellMult);

			func(RE::BGSEntryPoint::ENTRY_POINT::kModSellPrices, merchant, player, mult);
			logger::info("");
			logger::info("Merged Buy Mult: {}", *mult);

			if (!Options::ignoreLimits) {
				*mult = std::max(*mult, Settings::fMinBuyMult());
			}
			logger::info("{:-^40}", "");
		}

		static inline REL::Relocation<decltype(thunk)> func;
	};

	struct ApplyPerkEntries_Sell : BarterMenuHook
	{
		static inline constexpr REL::VariantOffset offset{ 0x534, 0x805, 0x536 };

		// Covers the call and the sellMult clamping, which is patched in pre_hook.
		// The buyMult clamping in between is wildcarded, since ApplyPerkEntries_Buy has already verified and patched it.
		static inline constexpr VariantSignature<
			"E8 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
			"F3 0F 11 45 70 F3 0F 10 0D ?? ?? ?? ?? F3 0F 10 55 68 0F 2F CA 72 03 0F 28 CA "
			"0F 2F 0D ?? ?? ?? ?? 76 09 C7 45 68 00 00 80 3F EB 05 F3 0F 11 4D 68",
			"E8 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
			"F3 0F 11 8D A0 00 00 00 F3 0F 10 05 ?? ?? ?? ?? F3 0F 5D 85 98 00 00 00 "
			"F3 0F 5D 05 ?? ?? ?? ?? F3 0F 11 85 98 00 00 00",
			"E8 ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? ?? "
			"F3 0F 11 45 70 F3 0F 10 0D ?? ?? ?? ?? F3 0F 10 55 68 0F 2F CA 72 03 0F 28 CA "
			"0F 2F 0D ?? ?? ?? ?? 76 09 C7 45 68 00 00 80 3F EB 05 F3 0F 11 4D 68">
			signature{};

		/// Disables min/maxing of sellMult.
		static void pre_hook() {
			logger::debug("Installing selling logic...");

			const auto base = relocation.address();

			if (REL::Module::IsAE()) {
				// minss xmm0, [rbp+98h] (F3 0F 5D 85 98 00 00 00)
				//                              vv
				// movss xmm0, [rbp+98h] (F3 0F 10 85 98 00 00 00)
				REL::safe_fill(base + 0x834, 0x10, 1);

				// Erase this:
				// minss xmm0, cs:gFloatOne (F3 0F 5D 05 ?? ?? ?? ??)
				REL::safe_fill(base + 0x83A, REL::NOP, 8);
			} else {
				// SE and VR don't use minss instruction and instead do it with ifs, so disabling it is a bit more complicated.
				const auto clamp = base + REL::VariantOffset{ 0x564, 0, 0x566 }.offset();

				// Erase this:
				// movss   xmm1, cs:fMaxSellMult
				REL::safe_fill(clamp, REL::NOP, 8);

				// Erase these:
				// comiss  xmm1, xmm2     (0F 2F CA)
				// jb      short          (72 03)
				REL::safe_fill(clamp + 0xD, REL::NOP, 5);

				// Erase these:
				// comiss  xmm1, cs:fOne       (0F 2F 0D ?? ?? ?? ??)
				// jbe     short               (76 09)
				// mov     [rbp+68h], 1.0f     (C7 45 68 00 00 80 3F)
				// jmp     short               (EB 05)
				REL::safe_fill(clamp + 0x15, REL::NOP, 0x12);

				// After the above, we should only have (where [rbp+104] is our sellMult):
				// movss   xmm2, [rbp+104]
				// movaps  xmm1, xmm2
				// movss   [rbp+104], xmm1
			}
		}

		static inline void post_hook() { logger::info("🪝 Installed selling logic"); }

		static void thunk(RE::BGSEntryPoint::ENTRY_POINT ep, RE::Actor* player, RE::Actor* merchant, float* mult) {
			logger::info("Player Sell Mult: {}", *mult);
			func(ep, player, merchant, mult);
			logger::info("Player Sell Mult with Perks: {}", *mult);
#ifndef NDEBUG
			if (Settings::fMaxSellMult() == 0.0f) {
				return;
			}
#endif
			float buyMult = 1.0f;

			func(RE::BGSEntryPoint::ENTRY_POINT::kModBuyPrices, merchant, player, &buyMult);
			logger::info("");
			logger::info("Merchant Buy Mult: {}", buyMult);

			func(RE::BGSEntryPoint::ENTRY_POINT::kModBuyPrices, merchant, player, mult);
			logger::info("");
			logger::info("Merged Sell Mult: {}", *mult);

			if (!Options::ignoreLimits) {
				*mult = std::min(*mult, Settings::fMaxSellMult());
			}
		}

		static inline REL::Relocation<decltype(thunk)> func;
	};

	void Install() {
		logger::info("{:*^40}", "HOOKS");

		stl::install_hook<CalculateBaseFactor>();
		stl::install_hook<ApplyPerkEntries_Buy>();
		stl::install_hook<ApplyPerkEntries_Sell>();
	}
}
