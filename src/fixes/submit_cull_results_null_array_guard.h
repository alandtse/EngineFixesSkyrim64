#pragma once

#include "installed_fixes.h"

#include <array>
#include <atomic>
#include <cstdint>

// BSCullingProcess::SubmitCullResults reads `a_objects->size` unchecked; callers derive the array from the
// shadow scene's portal graph (`&graph->alwaysRenderChildren`), which is null while a cell change is in flight.
namespace Fixes::SubmitCullResultsNullArrayGuard
{
    namespace detail
    {
        inline constexpr std::uint8_t kExpectedPrologue[] = {
            0x41, 0x56, 0x48, 0x83, 0xEC, 0x30, 0x48, 0xC7, 0x44, 0x24, 0x20, 0xFE, 0xFF, 0xFF, 0xFF, 0x48,
            0x89, 0x5C, 0x24, 0x40, 0x48, 0x89, 0x6C, 0x24, 0x48, 0x48, 0x89, 0x74, 0x24, 0x50, 0x48, 0x89,
            0x7C, 0x24, 0x58, 0x41, 0x0F, 0xB6, 0xE9, 0x4D, 0x8B, 0xD8, 0x48, 0x8B, 0xFA, 0x4C, 0x8B, 0xF1
        };

        inline constexpr std::uint8_t kEmptyArrayExitCheck[] = { 0x8B, 0x72, 0x10, 0x85, 0xF6, 0x0F, 0x84 };

        inline constexpr std::uintptr_t kMinPlausiblePointer = 0x10000;
        inline constexpr std::size_t    kEmptyArraySize = 0x20;

        using Objects_t = RE::BSTArray<RE::NiPointer<RE::NiAVObject>>;

        inline SafetyHookInline orig_Submit;
        inline alignas(8) std::array<std::byte, kEmptyArraySize> emptyArray{};
        inline std::atomic<std::uint64_t> substitutions{ 0 };

        inline void Submit(RE::BSCullingProcess* a_this, Objects_t* a_objects, RE::NiCamera* a_camera, bool a_filterByFlag, bool a_useJobs)
        {
            if (reinterpret_cast<std::uintptr_t>(a_objects) < kMinPlausiblePointer) {
                if (substitutions.fetch_add(1, std::memory_order_relaxed) == 0) {
                    logger::warn("SubmitCullResults received a null object array ({}); culling it as empty (logged once)"sv, static_cast<const void*>(a_objects));
                }
                a_objects = reinterpret_cast<Objects_t*>(emptyArray.data());
            }
            orig_Submit.unsafe_call<void>(a_this, a_objects, a_camera, a_filterByFlag, a_useJobs);
        }
    }

    inline void Install()
    {
        REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(74811, 76561) };  // BSCullingProcess::SubmitCullResults
        const auto                      sizeCheck = target.address() + REL::Relocate(0x56, 0x56, 0x5D);

        if (!REL::verify_code(target.address(), detail::kExpectedPrologue) ||
            !REL::verify_code(sizeCheck, detail::kEmptyArrayExitCheck)) {
            logger::warn("SubmitCullResults null array guard: unexpected bytes at {:X}, skipping"sv, target.address());
            return;
        }

        detail::orig_Submit = safetyhook::create_inline(target.address(), detail::Submit);
        if (!detail::orig_Submit) {
            logger::warn("SubmitCullResults null array guard: hook creation failed at {:X}, skipping"sv, target.address());
            return;
        }

        EF_INSTALLED("SubmitCullResultsNullArrayGuard"sv, "installed SubmitCullResults null array guard"sv);
    }
}
