#include <pch.h>

// Patches
#include <FasterWorkshop.h>

namespace Main
{
    // Config Options
    static REX::INI::Bool iFasterWorkshopPatch{ "Patches"sv, "EnableFasterWorkshopPatch"sv, true };

    // Helper Function
    template <typename Func>
    void ApplyPatch(std::string_view PatchName, bool ShouldApplyPatch, Func&& PatchInstallFunction)
    {
        if (!ShouldApplyPatch)
        {
            return;
        }

        REX::INFO("    Patching {}...", PatchName);

        if (PatchInstallFunction())
        {
            REX::INFO("        Successfully Patched!");
        }
        else
        {
            REX::WARN("        Failed to Patch!");
        }
    }

    // -------- PreLoad Patches -------- //

    void InstallPreLoadPatches()
    {
        REX::INFO("Installing PreLoad Patches...");

        ApplyPatch("FasterWorkshop", iFasterWorkshopPatch.GetValue(), FasterWorkshop::InstallPreLoad);

        REX::INFO("Installed PreLoad Patches!");
    }

    // -------- Event Patches -------- //

    void InstallEventPatches()
    {
        REX::INFO("Installing Event Patches...");

        ApplyPatch("FasterWorkshop", iFasterWorkshopPatch.GetValue(), FasterWorkshop::ClearBuiltMap);

        REX::INFO("Installed Event Patches!");
    }

    // -------- F4SE Functions -------- //

    void F4SEMessageListener(F4SE::MessagingInterface::Message* a_msg)
    {
        switch (a_msg->type)
        {
        case F4SE::MessagingInterface::kPostLoadGame:
        case F4SE::MessagingInterface::kPostSaveGame:
        case F4SE::MessagingInterface::kGameDataReady:
            InstallEventPatches();
            break;
        default:
            break;
        }
    }

    F4SE_PLUGIN_PRELOAD(const F4SE::LoadInterface* a_f4se)
    {
        // Init
        F4SE::Init(a_f4se);
        REX::INFO("Faster Workshop AE Initializing...");

        // Log Instruction Set
#if defined(__AVX512F__)
        REX::INFO("AVX512 Mode");
#elif defined(__AVX2__)
        REX::INFO("AVX2 Mode");
#elif defined(__AVX__)
        REX::INFO("AVX Mode");
#elif defined(__SSE2__)
        REX::INFO("SSE2 Mode");
#endif

        // Load the Config
        const auto config = REX::INI::SettingStore::GetSingleton();
        config->Init("Data/F4SE/Plugins/FasterWorkshopAE.ini", "Data/F4SE/Plugins/FasterWorkshopAECustom.ini");
        config->Load();

        // Get the Trampoline and Allocate
        auto& trampoline = REL::GetTrampoline();
        trampoline.create(32);

        // Listen for Messages (to Install PostInit Patches)
        auto MessagingInterface = F4SE::GetMessagingInterface();
        MessagingInterface->RegisterListener(F4SEMessageListener);
        REX::INFO("Started Listening for F4SE Message Callbacks.");

        // Install PreLoad Patches
        InstallPreLoadPatches();

        // Finished
        return true;
    }
}
