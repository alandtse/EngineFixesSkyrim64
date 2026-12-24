#pragma once

#include "installed_fixes.h"

#include <atomic>

// Main::PostReloadInit can run on a job thread (e.g. console coc) and clear the unlocked sun caster lists while
// shadow cull jobs append to them. The render thread clears the lists itself whenever an update is due.

namespace Fixes::VRSunCasterListRace
{
    namespace detail
    {
        inline constexpr std::ptrdiff_t kClearCallOffset = 0x4;

        // sub rsp, 38h; call ClearSunCasterLists
        inline constexpr std::uint8_t kExpectedEntry[] = { 0x48, 0x83, 0xEC, 0x38, 0xE8, 0xF7, 0x4A, 0xD6, 0x00 };

        // VR-only global with no address library id.
        inline constexpr REL::Offset kNextSunShadowUpdateFrame{ 0x3485798 };

        inline void ForceSunShadowUpdate()
        {
            static REL::Relocation<std::uint32_t*> nextUpdateFrame{ kNextSunShadowUpdateFrame };
            std::atomic_ref{ *nextUpdateFrame.get() }.store(0, std::memory_order_relaxed);
        }
    }

    inline void Install()
    {
        if (!REL::Module::IsVR())
            return;

        REL::Relocation<std::uintptr_t> postReloadInit{ REL::ID(35596) };
        if (!REL::verify_code(postReloadInit.address(), detail::kExpectedEntry)) {
            logger::warn("VR sun caster list race fix: unexpected bytes at PostReloadInit (already hooked by another plugin?), skipped"sv);
            return;
        }

        REL::Relocation<std::uintptr_t> clearCall{ postReloadInit.address() + detail::kClearCallOffset };
        clearCall.write_call<5>(detail::ForceSunShadowUpdate);

        EF_INSTALLED("VRSunCasterListRace"sv, "installed VR sun caster list race fix"sv);
    }
}
