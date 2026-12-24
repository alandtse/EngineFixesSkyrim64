#pragma once

#include "installed_fixes.h"
#include "util.h"

#include <algorithm>

namespace Fixes::RemovedLightSurfaceLists
{
    // The scene erases a light without taking it off the geometry it lit; only the light's destructor or ClearGeometryList does,
    // so while anything else holds the light that geometry keeps drawing it.
    namespace detail
    {
        using Lights = RE::BSTArray<RE::NiPointer<RE::BSLight>>;

        constexpr std::uint8_t kCallOpcode = 0xE8;
        constexpr std::size_t  kCallSize = 5;
        constexpr auto         kMinVRAddressLibrary = "0.316.0";

        inline void ErrorOnce(std::atomic<bool>& a_told, std::string_view a_what) noexcept
        {
            if (a_told.exchange(true))
                return;
            try {
                logger::error("RemovedLightSurfaceLists: {}"sv, a_what);
            } catch (...) {
            }
        }

        // the erase takes the whole array when the count equals its size, whatever the index
        inline std::vector<RE::NiPointer<RE::BSLight>> Erasing(const Lights& a_lights, std::uint32_t a_index, std::uint32_t a_count)
        {
            const auto                              size = a_lights.size();
            const auto                              first = a_count == size ? 0u : (std::min)(a_index, size);
            const auto                              last = a_count == size ? size : first + (std::min)(a_count, size - first);
            std::vector<RE::NiPointer<RE::BSLight>> lights;
            for (auto i = first; i < last; ++i) {
                if (const auto& light = a_lights[i]; light && !light->geomList.empty())
                    lights.push_back(light);
            }
            return lights;
        }

        inline REL::Relocation<void(Lights*, std::uint32_t, std::uint32_t)> engineErase;

        template <std::size_t N>
        struct Erase
        {
            static void thunk(Lights* a_lights, std::uint32_t a_index, std::uint32_t a_count)
            {
                static std::atomic<bool> toldHold{ false };
                static std::atomic<bool> toldErase{ false };
                static std::atomic<bool> toldClear{ false };

                std::vector<RE::NiPointer<RE::BSLight>> erasing;
                try {
                    if (a_lights)
                        erasing = Erasing(*a_lights, a_index, a_count);
                } catch (...) {
                    ErrorOnce(toldHold, "the lights of an erase could not be held; they were left on their geometry"sv);
                }

                const auto  size = a_lights ? a_lights->size() : 0u;
                const auto* target = a_index < size ? (*a_lights)[a_index].get() : nullptr;
                try {
                    func(a_lights, a_index, a_count);
                } catch (...) {
                    ErrorOnce(toldErase, "the call after ours at a light erase threw"sv);
                    // the per-light pass (106335) takes the same index again: a light still in the array keeps it looping for good.
                    // The hook may have moved it before it threw, so it is erased where it stands now
                    if (target && a_lights->size() == size) {
                        const auto found = std::ranges::find(*a_lights, target, [](const auto& a_light) { return a_light.get(); });
                        const auto at = static_cast<std::uint32_t>(found - a_lights->begin());
                        if (at < size && a_count <= size - at)
                            engineErase(a_lights, at, a_count);
                    }
                }

                for (const auto& light : erasing) {
                    try {
                        if (!light->geomList.empty())
                            light->ClearGeometryList();
                    } catch (...) {
                        ErrorOnce(toldClear, "taking an erased light off its geometry threw"sv);
                    }
                }
            }

            static inline REL::Relocation<decltype(thunk)> func;
        };

        inline bool CallsErase(std::uintptr_t a_site, std::uintptr_t a_erase, bool& a_hookedElsewhere)
        {
            std::array<std::uint8_t, kCallSize> code{};
            std::memcpy(code.data(), reinterpret_cast<const void*>(a_site), code.size());
            if (code[0] != kCallOpcode)
                return false;
            std::int32_t rel = 0;
            std::memcpy(&rel, code.data() + 1, sizeof(rel));
            const auto target = a_site + kCallSize + static_cast<std::intptr_t>(rel);
            const auto [moduleBase, moduleEnd] = util::GetModuleImageBounds();
            a_hookedElsewhere = target != a_erase && (target < moduleBase || target >= moduleEnd);
            return target == a_erase || a_hookedElsewhere;
        }

        template <std::size_t N>
        bool Hook(std::uintptr_t a_site, std::uintptr_t a_erase, std::string_view a_name)
        {
            bool hookedElsewhere = false;
            if (!CallsErase(a_site, a_erase, hookedElsewhere)) {
                logger::warn("RemovedLightSurfaceLists: {} does not call the light array erase, skipped"sv, a_name);
                return false;
            }
            if (hookedElsewhere)
                logger::info("RemovedLightSurfaceLists: {} is already hooked by another module, chained after it"sv, a_name);
            Erase<N>::func = SKSE::GetTrampoline().write_call<5>(a_site, Erase<N>::thunk);
            return true;
        }
    }

    inline void Install()
    {
        static std::atomic<bool> installed{ false };
        if (installed.exchange(true)) {
            logger::warn("RemovedLightSurfaceLists: install ran a second time, skipped"sv);
            return;
        }

        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("RemovedLightSurfaceLists: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const auto version = REL::Module::get().version();
        if (version != REL::Version{ 1, 4, 15, 0 } && version != REL::Version{ 1, 5, 97, 0 } && version != REL::Version{ 1, 6, 1170, 0 } &&
            version != REL::Version{ 1, 7, 104, 0 }) {
            logger::warn("RemovedLightSurfaceLists: the call sites are not verified on {}, skipped"sv, version.string("."));
            return;
        }

        const auto erase = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(99773, 106419) }.address();
        detail::engineErase = erase;

        const REL::Relocation<std::uintptr_t> drain{ RELOCATION_ID(99699, 106333), REL::VariantOffset(0xEA, 0x134, 0xEA) };
        int                                   hooked = detail::Hook<0>(drain.address(), erase, "the RemoveLight queue drain"sv);
        if (REL::Module::IsAE()) {
            const REL::Relocation<std::uintptr_t> pass{ REL::ID(106335), 0x732 };
            hooked += detail::Hook<1>(pass.address(), erase, "the per-light pass"sv);
        } else {
            const REL::Relocation<std::uintptr_t> purge{ REL::ID(99774), 0x27 };
            hooked += detail::Hook<2>(purge.address(), erase, "the stale light purge"sv);
        }

        if (!hooked) {
            logger::warn("RemovedLightSurfaceLists: no call site matched, the fix is not installed"sv);
            return;
        }
        EF_INSTALLED("RemovedLightSurfaceLists"sv, "installed removed light surface lists fix at {} site(s)"sv, hooked);
    }
}
