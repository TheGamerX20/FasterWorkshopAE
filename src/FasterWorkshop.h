#pragma once

namespace FasterWorkshop
{
	// Relocations
	REL::Relocation<std::uintptr_t> HookLeafTarget{ REL::ID(2195247), REL::Offset(0x93) };
	REL::Relocation<std::uintptr_t> HookNonLeafTarget{ REL::ID(2195021), REL::Offset(0xDA) };
	REL::Relocation<std::uintptr_t> HookIconLoadLagTarget{ REL::ID(2224975), REL::Offset(0x3A0) };

	// Constructible Object Map
	std::unordered_map<const RE::BGSKeyword*, std::vector<const RE::BGSConstructibleObject*>> g_cobjMap;

	// ---- Game Functions ---- //

	inline bool WorkshopCanShowRecipe(const RE::BGSConstructibleObject* a_recipe, const RE::BGSKeyword* a_filter)
	{
		using func_t = decltype(&WorkshopCanShowRecipe);
		static REL::Relocation<func_t> func{ REL::ID(2194978) };
		return func(a_recipe, a_filter);
	}

	inline const RE::BGSKeyword* GetKeywordByIndex(RE::KeywordType a_type, std::uint16_t a_index)
	{
		using func_t = decltype(&GetKeywordByIndex);
		static REL::Relocation<func_t> func{ REL::ID(2206423) };
		return func(a_type, a_index);
	}

	// ---- Patch Details ---- //

	namespace detail
	{
		inline static auto TryBuildMap() noexcept -> void
		{
			// Only Build if necessary
			if (g_cobjMap.empty())
			{
				REX::INFO("Building Map...");

				// Data Handler
				const auto dataHandler = RE::TESDataHandler::GetSingleton();

				if (!dataHandler)
				{
					REX::INFO("Invalid DataHandler");
					return;
				}

				// Objects Array
				auto objectArray{ dataHandler->GetFormArray<RE::BGSConstructibleObject>() };
				
				if (objectArray.empty())
				{
					REX::INFO("Empty Objects Array.");
					return;
				}

				REX::INFO("Objects Array Size: {}", objectArray.size());

				if (objectArray.size() > 50000)
				{
					REX::WARN("Warning: Objects Array is larger than 50,000!");
				}

				// Objects Loop
				for (const auto& object : objectArray)
				{
					if (!object || !object->createdItem)
					{
						continue;
					}

					/*// Skip Possibly Corrupt Objects
					if (object->filterKeywords.size > 100)
					{
						REX::INFO("Keyword Count is greater than 100. This Object is probably corrupt and will be skipped.");
						
						RE::TESFile* fileptr = object->GetFile();
						if (fileptr)
						{
							std::uintptr_t filename{ static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(fileptr) + 0x70) };
							REX::INFO("Filename: %s", filename);
						}
						else
						{
							REX::INFO("File is Null.");
						}

						REX::INFO("Item FormID: 0x%08X", object->formID);
						REX::INFO("Keyword Count: {}", object->filterKeywords.size);

						continue;
					}*/

					// Use only 1 Keyword from Possibly Corrupt Objects
					if (object->filterKeywords.size > 32)
					{
						object->filterKeywords.size = 1;
					}

					// Recipe Filter
					auto recipeFiltered{ std::span{object->filterKeywords.array, object->filterKeywords.size} };

					if (recipeFiltered.empty())
					{
						REX::INFO("Keyword Count is Empty.");
						continue;
					}

					for (int i{ 0 }; i < recipeFiltered.size(); ++i)
					{
						if ((recipeFiltered.data() + i) == nullptr)
						{
							REX::INFO("recipeFiltered.data() + {} is Null.", i);
							continue;
						}

						auto& keywordValue{ recipeFiltered[i] };
						if (const RE::BGSKeyword* keyword{ GetKeywordByIndex(RE::KeywordType::kRecipeFilter, keywordValue.keywordIndex) }; keyword)
						{
							if (WorkshopCanShowRecipe(object, keyword))
							{
								g_cobjMap[keyword].push_back(object);
							}
						}
					}
				}

				REX::INFO("Map Built. {} Map Key Elements. {} Total COBJ Elements Processed.", g_cobjMap.size(), objectArray.size());
				
				std::size_t total{};
				for (const auto& [key, value] : g_cobjMap)
				{
					total += value.size();
				}

				REX::INFO("Total COBJ Elements in Map: {}", total);
			}
		}

		inline static auto HandlerMatches(const RE::BGSConstructibleObject* obj, const RE::BGSKeyword* keyword) noexcept -> bool
		{
			TryBuildMap();

			if (g_cobjMap.contains(keyword))
			{
				for (auto* cobj : g_cobjMap[keyword])
				{
					if (obj == cobj)
					{
						return true;
					}
				}
			}

			return false;
		}
	}

	// ---- Install Functions ---- //

	inline bool InstallPreLoad()
	{
		auto& trampoline = REL::GetTrampoline();
		trampoline.write_call<5>(HookLeafTarget.address(), reinterpret_cast<std::uintptr_t>(detail::HandlerMatches));
		trampoline.write_call<5>(HookNonLeafTarget.address(), reinterpret_cast<std::uintptr_t>(detail::HandlerMatches));

		std::array Payload{ std::uint8_t{0x66}, std::uint8_t{0x90} };
		REL::WriteSafe(HookIconLoadLagTarget.address(), Payload.data(), Payload.size());

		return true;
	}

	inline bool ClearBuiltMap()
	{
		REX::INFO("Clearing COBJ Map");

		g_cobjMap.clear();
		g_cobjMap.reserve(3000);

		return true;
	}
}
