#pragma once

#include "installed_fixes.h"

namespace Fixes::RemovedLightSurfaceLists
{
    // The scene erases a light from its active list without taking it off the light lists of the geometry it lit; only the
    // light's destructor or ClearGeometries does that, so while anything else holds the light that geometry keeps drawing it.
    namespace detail
    {
        using Lights = RE::BSTArray<RE::NiPointer<RE::BSLight>>;

        constexpr std::uint8_t kCallOpcode = 0xE8;
        constexpr std::size_t  kCallSize = 5;
        constexpr std::size_t  kPeHeaderOffset = 0x3C;     // IMAGE_DOS_HEADER::e_lfanew
        constexpr std::size_t  kSizeOfImageOffset = 0x50;  // IMAGE_NT_HEADERS64::OptionalHeader.SizeOfImage

        inline REL::Relocation<void(RE::BSLight*)> clearGeometries;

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

        // the lights are held through the erase and cleared only once it went through; no C++ exception may leave into the game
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

                // the call this replaced can be another plugin's hook of the same erase
                try {
                    func(a_lights, a_index, a_count);
                } catch (...) {
                    ErrorOnce(toldErase, "the call after ours at a light erase threw; the lights were left as they were"sv);
                    return;
                }

                try {
                    // a light only our hold keeps alive is cleared by its own destructor; a hook chained before ours may have
                    // cleared the rest already
                    for (const auto& light : erasing) {
                        if (light->GetRefCount() > 1 && !light->geomList.empty())
                            clearGeometries(light.get());
                    }
                } catch (...) {
                    ErrorOnce(toldClear, "taking an erased light off its geometry threw"sv);
                }
            }

            static inline REL::Relocation<decltype(thunk)> func;
        };

        inline bool InExe(std::uintptr_t a_address)
        {
            const auto    base = REL::Module::get().base();
            std::int32_t  peHeader = 0;
            std::uint32_t imageSize = 0;
            std::memcpy(&peHeader, reinterpret_cast<const void*>(base + kPeHeaderOffset), sizeof(peHeader));
            std::memcpy(&imageSize, reinterpret_cast<const void*>(base + peHeader + kSizeOfImageOffset), sizeof(imageSize));
            return a_address >= base && a_address < base + imageSize;
        }

        // a site is patched while it calls the light array erase, or another module that hooked the same call (a call out of the
        // exe's image)
        inline bool CallsErase(std::uintptr_t a_site, std::uintptr_t a_erase, bool& a_hookedElsewhere)
        {
            std::array<std::uint8_t, kCallSize> code{};
            std::memcpy(code.data(), reinterpret_cast<const void*>(a_site), code.size());
            if (code[0] != kCallOpcode)
                return false;
            std::int32_t rel = 0;
            std::memcpy(&rel, code.data() + 1, sizeof(rel));
            const auto target = a_site + kCallSize + static_cast<std::intptr_t>(rel);
            a_hookedElsewhere = target != a_erase && !InExe(target);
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
        // a second run would find our own thunk at each site and chain it to itself
        static std::atomic<bool> installed{ false };
        if (installed.exchange(true)) {
            logger::warn("RemovedLightSurfaceLists: install ran a second time, skipped"sv);
            return;
        }

        if (REL::Module::IsVR()) {
            logger::warn("RemovedLightSurfaceLists: the VR call sites are not verified, skipped"sv);
            return;
        }

        // only the runtimes whose call sites were read; elsewhere an offset may land on another call out of the exe
        const auto version = REL::Module::get().version();
        if (version != REL::Version{ 1, 5, 97, 0 } && version != REL::Version{ 1, 6, 1170, 0 } &&
            version != REL::Version{ 1, 7, 104, 0 }) {
            logger::warn("RemovedLightSurfaceLists: the call sites are not verified on {}, skipped"sv, version.string("."));
            return;
        }

        detail::clearGeometries = REL::Relocation<void(RE::BSLight*)>{ RELOCATION_ID(101298, 108285) };
        const auto erase = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(99773, 106419) }.address();

        // ShadowSceneNode's RemoveLight queue drain; SE's light pass erases through a function that clears the light first
        const REL::Relocation<std::uintptr_t> drain{ RELOCATION_ID(99699, 106333), REL::VariantOffset(0xEA, 0x134, 0x0) };
        int                                   hooked = detail::Hook<0>(drain.address(), erase, "the RemoveLight queue drain"sv);
        if (REL::Module::IsAE()) {
            const REL::Relocation<std::uintptr_t> pass{ REL::ID(106335), 0x732 };
            hooked += detail::Hook<1>(pass.address(), erase, "the per-light pass"sv);
        }

        if (!hooked) {
            logger::warn("RemovedLightSurfaceLists: no call site matched, the fix is not installed"sv);
            return;
        }
        EF_INSTALLED("RemovedLightSurfaceLists"sv, "installed removed light surface lists fix at {} site(s)"sv, hooked);
    }
}
