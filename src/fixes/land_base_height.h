#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstdint>

namespace Fixes::LandBaseHeight
{
    namespace detail
    {
        inline constexpr auto                         kMinVRAddressLibrary = "0.283.0";
        inline constexpr std::array<std::uint8_t, 24> kExpectedPrologue{ 0x48, 0x8B, 0xC4, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0xC7, 0x40, 0xB8, 0xFE, 0xFF, 0xFF, 0xFF };

        inline safetyhook::InlineHook orig_AllocateLoadedData;

        inline bool AllocateLoadedData(RE::TESObjectLAND* a_land)
        {
            const auto allocated = orig_AllocateLoadedData.call<bool>(a_land);
            // unk49C0 is added to every height, and a reused buffer still holds the value of its last cell
            if (allocated)
                a_land->loadedData->unk49C0 = 0;
            return allocated;
        }
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("LandBaseHeight: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(18365, 18788) };
        if (!REL::verify_code(target.address(), detail::kExpectedPrologue)) {
            logger::warn("LandBaseHeight: unexpected bytes at {:X}, skipped"sv, target.address());
            return;
        }

        detail::orig_AllocateLoadedData = safetyhook::create_inline(target.address(), detail::AllocateLoadedData);
        if (!detail::orig_AllocateLoadedData) {
            logger::error("LandBaseHeight: the land data allocation could not be hooked"sv);
            return;
        }
        EF_INSTALLED("LandBaseHeight"sv, "installed land base height fix"sv);
    }
}
