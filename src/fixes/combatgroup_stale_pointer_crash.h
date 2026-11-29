#pragma once

#include "installed_fixes.h"

// Actor::GetCombatGroup() can return a non-null pointer that isn't a valid CombatGroup*
// (observed: 0x1) when read concurrently with SetCombatGroup on another thread; every
// caller's next dereference is then a wild read. Validating the getter's result protects
// every virtual caller (vanilla and every plugin) without a guard in each one.

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>

namespace Fixes::CombatGroupStalePointerCrash
{
    namespace detail
    {
        // The first 64KiB of address space is never mapped on Windows; anything below it
        // (e.g. the observed 0x1) is never a real CombatGroup* and is safe to reject.
        [[nodiscard]] inline bool LooksLikeValidPointer(std::uintptr_t a_ptr) noexcept
        {
            return a_ptr >= 0x10000;
        }

        // `mov rax, [rcx+disp32]` starts every vanilla getter on all runtimes.
        inline constexpr std::array<std::uint8_t, 3> kGetterPrefix{ 0x48, 0x8B, 0x81 };

        [[nodiscard]] inline bool IsVanillaGetter(std::uintptr_t a_vtable, std::size_t a_slot) noexcept
        {
            const auto target = reinterpret_cast<const std::uintptr_t*>(a_vtable)[a_slot];
            return std::ranges::equal(kGetterPrefix, std::span{ reinterpret_cast<const std::uint8_t*>(target), kGetterPrefix.size() });
        }

        // One instantiation per vtable, so each keeps its own original.
        template <std::size_t N>
        struct GetCombatGroup
        {
            static RE::CombatGroup* thunk(const RE::Actor* a_this)
            {
                auto* group = func(a_this);
                return LooksLikeValidPointer(reinterpret_cast<std::uintptr_t>(group)) ? group : nullptr;
            }

            static inline REL::Relocation<decltype(thunk)> func;
        };

        template <std::size_t N>
        [[nodiscard]] bool Hook(REL::VariantID a_vtable, std::size_t a_slot, std::string_view a_name)
        {
            REL::Relocation<std::uintptr_t> vtable{ a_vtable };
            if (!IsVanillaGetter(vtable.address(), a_slot)) {
                logger::warn("combat group stale pointer crash fix: unexpected {} getter, skipped"sv, a_name);
                return false;
            }
            GetCombatGroup<N>::func = vtable.write_vfunc(a_slot, GetCombatGroup<N>::thunk);
            return true;
        }
    }

    inline void Install()
    {
        const std::size_t slot = REL::Module::IsVR() ? 0xD6 : 0xD4;

        // PlayerCharacter overrides the getter, so its vtable needs its own hook.
        const std::array hooked{
            detail::Hook<0>(RE::Actor::VTABLE[0], slot, "Actor"sv),
            detail::Hook<1>(RE::Character::VTABLE[0], slot, "Character"sv),
            detail::Hook<2>(RE::PlayerCharacter::VTABLE[0], slot, "PlayerCharacter"sv),
        };

        if (std::ranges::count(hooked, true) == std::ssize(hooked))
            EF_INSTALLED("CombatGroupStalePointerCrash"sv, "installed combat group stale pointer crash fix"sv);
    }
}
