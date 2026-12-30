#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace Fixes::PathFollowerRaceCrash
{
    namespace detail
    {
        inline constexpr std::size_t kPlannerAgentVtable = 1;
        inline constexpr std::size_t kUpdateLargeDeltaSlot = 0x3;
        inline constexpr auto        kPlannerAgentOffset = static_cast<std::ptrdiff_t>(offsetof(RE::MovementAgentPathFollowerVirtual, vptr_IMovementPlannerAgent));

        inline constexpr std::array<std::uint8_t, 24> kExpectedPrologue{ 0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x49, 0x8B, 0xF8, 0x48, 0x8B, 0xF2, 0x48, 0x8B, 0xD9 };

        using UpdateLargeDelta_t = void (*)(void*, void*, void*);
        inline UpdateLargeDelta_t originalUpdateLargeDelta = nullptr;

        inline void UpdateLargeDelta(void* a_plannerAgent, void* a_updateData, void* a_returnData)
        {
            auto* follower = SKSE::stl::adjust_pointer<RE::MovementAgentPathFollowerVirtual>(a_plannerAgent, -kPlannerAgentOffset);

            const RE::BSWriteLockGuard guard(follower->lock);
            originalUpdateLargeDelta(a_plannerAgent, a_updateData, a_returnData);
        }
    }

    inline void Install()
    {
        if (util::IsAE1799()) {
            logger::info("PathFollowerRaceCrash: the game already has this fix, skipped"sv);
            return;
        }

        REL::Relocation<std::uintptr_t> vtbl{ RE::MovementAgentPathFollowerVirtual::VTABLE[detail::kPlannerAgentVtable] };
        const auto                      target = reinterpret_cast<const std::uintptr_t*>(vtbl.address())[detail::kUpdateLargeDeltaSlot];
        if (!REL::verify_code(target, detail::kExpectedPrologue)) {
            logger::warn("PathFollowerRaceCrash: unexpected slot {:#x} target, skipped"sv, detail::kUpdateLargeDeltaSlot);
            return;
        }

        detail::originalUpdateLargeDelta = reinterpret_cast<detail::UpdateLargeDelta_t>(target);
        vtbl.write_vfunc(detail::kUpdateLargeDeltaSlot, detail::UpdateLargeDelta);
        EF_INSTALLED("PathFollowerRaceCrash"sv, "installed path follower race crash fix"sv);
    }
}
