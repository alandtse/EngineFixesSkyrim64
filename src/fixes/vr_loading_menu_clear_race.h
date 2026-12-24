#pragma once

#include "installed_fixes.h"

#include <REX/W32/KERNEL32.h>

// LoadingMenu::ProcessMessage can run on a job thread (e.g. console coc) and clear the menu render targets through
// the immediate context while the render thread is drawing. A skipped clear stays pending for the next world draw.

namespace Fixes::VRLoadingMenuClearRace
{
    namespace detail
    {
        // LoadingMenu::ProcessMessage has no VR address library id; LoadingMenu::Accept directly precedes it.
        inline constexpr REL::ID        kLoadingMenuAccept{ 51044 };
        inline constexpr std::ptrdiff_t kClearCallOffset = 0x20B;

        // call ClearMenuRenderTargets; mov rcx, [rip+...]
        inline constexpr std::uint8_t kExpectedCall[] = { 0xE8, 0x90, 0x54, 0xA6, 0x00, 0x48, 0x8B, 0x0D };

        inline REL::Relocation<void (*)()> g_clearMenuRenderTargets;

        // Never blocks: the render thread can hold this lock while waiting for the job that got here.
        inline void ClearMenuRenderTargetsIfUnlocked()
        {
            auto* lock = &RE::BSGraphics::Renderer::GetSingleton()->GetLock();
            if (!REX::W32::TryEnterCriticalSection(lock))
                return;

            const REX::TScopeExit unlock{ [lock] { REX::W32::LeaveCriticalSection(lock); } };
            g_clearMenuRenderTargets();
        }
    }

    inline void Install()
    {
        if (!REL::Module::IsVR())
            return;

        REL::Relocation<std::uintptr_t> clearCall{ detail::kLoadingMenuAccept, detail::kClearCallOffset };
        if (!REL::verify_code(clearCall.address(), detail::kExpectedCall)) {
            logger::warn("VR loading menu clear race fix: unexpected bytes in LoadingMenu::ProcessMessage, skipped"sv);
            return;
        }

        detail::g_clearMenuRenderTargets = clearCall.write_call<5>(detail::ClearMenuRenderTargetsIfUnlocked);

        EF_INSTALLED("VRLoadingMenuClearRace"sv, "installed VR loading menu clear race fix"sv);
    }
}
