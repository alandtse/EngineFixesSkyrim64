#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/msvc_sink.h>
#include <spdlog/spdlog.h>

#include "clean_cosaves.h"
#include "fixes/bslightingshader_parallax_bug.h"
#include "fixes/fixes.h"
#include "fixes/havok_material_lookup_guard.h"
#include "fixes/messagebox_mainmenu.h"
#include "fixes/orphaned_casting_light.h"
#include "fixes/save_screenshots.h"
#include "fixes/stuck_mouse_buttons.h"
#include "fixes/tree_reflections.h"
#include "installed_fixes.h"
#include "memory/allocator.h"
#include "memory/memory.h"
#include "patches/patches.h"
#include "patches/save_added_sound_categories.h"
#include "settings.h"
#include "warnings/warnings.h"

bool g_isPreloaded = false;

std::chrono::high_resolution_clock::time_point start;

void MessageHandler(SKSE::MessagingInterface::Message* a_msg)
{
    switch (a_msg->type) {
    case SKSE::MessagingInterface::kPostLoad:
        // every SKSE plugin DLL is mapped by now; let the slot guards accept their vfunc hooks
        util::RefreshLoadedImages();
        break;
    case SKSE::MessagingInterface::kDataLoaded:
        {
            util::RefreshLoadedImages();
            if (Settings::General::bCleanSKSECoSaves.GetValue())
                Util::CoSaves::Clean();
            if (Settings::Patches::bSaveAddedSoundCategories.GetValue())
                Patches::SaveAddedSoundCategories::LoadVolumes();
            // need ini settings
            if (Settings::Fixes::bSaveScreenshots.GetValue())
                Fixes::SaveScreenshots::Install();
            if (Settings::Fixes::bStuckMouseButtons.GetValue())
                Fixes::StuckMouseButtons::Install();
            // need to make sure enb dll has loaded
            if (Settings::Fixes::bTreeReflections.GetValue())
                Fixes::TreeReflections::Install();
            // need to detect community shaders
            if (Settings::Fixes::bBSLightingShaderParallaxBug.GetValue())
                Fixes::BSLightingShaderParallaxBug::Install();
            if (Settings::Warnings::bRefHandleLimit.GetValue()) {
                Warnings::WarnActiveRefrHandleCount(Settings::Warnings::uRefrMainMenuLimit.GetValue());
            }
            Patches::InstallDelayed();
            Fixes::MessageBoxMainMenu::OnDataLoaded();
            Fixes::HavokMaterialLookupGuard::ReportRecoveries();

            auto timeElapsed = std::chrono::high_resolution_clock::now() - start;
            logger::info("time to main menu {}"sv, std::chrono::duration_cast<std::chrono::milliseconds>(timeElapsed).count());

            break;
        }
    case SKSE::MessagingInterface::kPreLoadGame:
        Fixes::OrphanedCastingLight::OnPreLoadGame();
        break;
    case SKSE::MessagingInterface::kPostLoadGame:
        {
            Fixes::OrphanedCastingLight::OnPostLoadGame();
            Fixes::HavokMaterialLookupGuard::ReportRecoveries();
            if (Settings::Warnings::bRefHandleLimit.GetValue()) {
                Warnings::WarnActiveRefrHandleCount(Settings::Warnings::uRefrLoadedGameLimit.GetValue());
            }
        }
    default:
        break;
    }
}

void OpenLog()
{
    auto path = SKSE::log::log_directory();

    if (!path)
        return;

    *path /= "EngineFixes.log";

    std::vector<spdlog::sink_ptr> sinks{
        std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true),
        std::make_shared<spdlog::sinks::msvc_sink_mt>()
    };

    auto logger = std::make_shared<spdlog::logger>("global", sinks.begin(), sinks.end());

#ifndef NDEBUG
    logger->set_level(spdlog::level::debug);
    logger->flush_on(spdlog::level::debug);
#else
    logger->set_level(spdlog::level::info);
    logger->flush_on(spdlog::level::info);
#endif

    spdlog::set_default_logger(std::move(logger));
    spdlog::set_pattern("[%Y-%m-%d %T.%e][%-16s:%-4#][%L]: %v");
}

extern "C" __declspec(dllexport) void __stdcall Initialize()
{
    // SKSE's native preload and the d3dx9_42.dll preloader can both call this on the flat runtimes;
    // set once the runtime check passes, so a run that stops partway is never repeated over its own patches
    if (g_isPreloaded)
        return;

    start = std::chrono::high_resolution_clock::now();
    OpenLog();

    logger::info("EngineFixes v{}.{}.{} PreLoad"sv, Version::MAJOR, Version::MINOR, Version::PATCH);

    const auto ver = REL::Module::get().version();
    const auto minVer = REL::Module::IsVR() ? SKSE::RUNTIME_VR_1_4_15 :
                        REL::Module::IsAE() ? SKSE::RUNTIME_SSE_1_6_1170 :
                                              SKSE::RUNTIME_SSE_1_5_97;
    if (ver < minVer) {
        logger::error("Unsupported runtime version {}"sv, ver);
        return;
    }

    g_isPreloaded = true;

    auto& trampoline = SKSE::GetTrampoline();
    // ~50 branch/call hooks + 31 code caves across the SE/AE/VR fixes overflow the old 2 KiB pool
    // (manifested as "Failed to handle allocation request" on VR). 16 KiB leaves comfortable headroom.
    trampoline.create(1 << 14);

    Settings::Load();

    if (Settings::General::bVerboseLogging.GetValue()) {
        spdlog::set_level(spdlog::level::trace);
        spdlog::flush_on(spdlog::level::trace);

        logger::trace("enabled verbose logging"sv);
    }

    Memory::Install();
    Patches::Install();
    Fixes::Install();

    if (Settings::Warnings::bDupeAddonNodes.GetValue())
        Warnings::WarnDupeAddonNodes::Install();
}

extern "C" __declspec(dllexport) bool EngineFixes_IsFixInstalled(const char* a_name)
{
    return a_name && InstalledFixes::IsPubliclyInstalled(a_name);
}

extern "C" __declspec(dllexport) constinit auto SKSEPlugin_Version = []() {
    SKSE::PluginVersionData v;
    v.PluginVersion(Version::MAJOR);
    v.PluginName(Version::PROJECT);
    v.AuthorName("aers");
    v.UsesAddressLibrary();
    v.UsesUpdatedStructs();
    v.CompatibleVersions({ SKSE::RUNTIME_SSE_1_5_97, SKSE::RUNTIME_SSE_1_6_1170, SKSE::RUNTIME_SSE_1_7_99, SKSE::RUNTIME_VR_1_4_15 });

    return v;
}();

// SE 1.5.97 still requires SKSEPlugin_Query for the preloader path
SKSE_PLUGIN_QUERY(const SKSE::QueryInterface*, SKSE::PluginInfo* a_info)
{
    if (!g_isPreloaded) {
        OpenLog();
        logger::error("plugin did not preload, please install the preloader");

        std::wostringstream messageBoxText;
        messageBoxText << L"ERROR: Engine Fixes did not pre-load and fixes are not active. Please verify the installation of d3dx9_42.dll from the Part 2 archive. This file must reside in the main game folder alongside SkyrimSE.exe, or be properly installed with your mod manager's root folder functionality.\r\n"sv;
        messageBoxText << L"Skyrim will now close.";
        REX::W32::MessageBoxW(nullptr, messageBoxText.str().c_str(), L"Engine Fixes", MB_OK);

        spdlog::default_logger()->flush();
        ::TerminateProcess(::GetCurrentProcess(), EXIT_SUCCESS);

        return false;
    }

    a_info->infoVersion = SKSE::PluginInfo::kVersion;
    a_info->name = Version::PROJECT.data();
    a_info->version = Version::MAJOR;

    return true;
}

// Native preload hook (SKSE >= 2.2.7, confirmed present in the AE/1.7.99 build). SKSE calls
// this itself during its own PreInit phase if it finds the export -- an older SKSE build (or
// VR's, if it hasn't picked up this feature) simply never calls it, and the third-party
// d3dx9_42.dll path below remains the fallback. Initialize's g_isPreloaded guard means whichever
// path fires first wins; the other becomes a harmless no-op.
SKSE_PLUGIN_PRELOAD(const SKSE::LoadInterface*)
{
    Initialize();

    return true;
}

SKSE_PLUGIN_LOAD(const SKSE::LoadInterface* a_skse)
{
    if (!g_isPreloaded) {
        // init with log
        SKSE::Init(a_skse);

        logger::error("plugin did not preload, please install the preloader");

        std::wostringstream messageBoxText;
        messageBoxText << L"ERROR: Engine Fixes did not pre-load and fixes are not active. Please verify the installation of d3dx9_42.dll from the Part 2 archive. This file must reside in the main game folder alongside SkyrimSE.exe, or be properly installed with your mod manager's root folder functionality.\r\n"sv;
        messageBoxText << L"Skyrim will now close.";
        REX::W32::MessageBoxW(nullptr, messageBoxText.str().c_str(), L"Engine Fixes", MB_OK);

        spdlog::default_logger()->flush();
        ::TerminateProcess(::GetCurrentProcess(), EXIT_SUCCESS);

        return false;
    }

    SKSE::Init(a_skse, false);

    logger::info("EngineFixes v{}.{}.{} SKSE Load"sv, Version::MAJOR, Version::MINOR, Version::PATCH);

    const auto messaging = SKSE::GetMessagingInterface();
    if (!messaging->RegisterListener("SKSE", MessageHandler)) {
        logger::error("Failed to register messaging interface listener"sv);
        return false;
    }

    return true;
}
