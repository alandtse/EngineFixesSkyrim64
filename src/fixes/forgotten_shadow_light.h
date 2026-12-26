#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstdint>

namespace Fixes::ForgottenShadowLight
{
    // When the scene goes over its queued lights it also drops the plain lights nothing but the scene holds any more, never the shadow
    // lights. One whose owner went without a removal the scene could act on stays, lit and casting, until the cell changes.
    namespace detail
    {
        inline constexpr auto                         kMinVRAddressLibrary = "0.268.0";
        inline constexpr std::array<std::uint8_t, 25> kExpectedPrologue{ 0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55,
            0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x48 };

        inline safetyhook::InlineHook orig_ProcessQueuedLights;

        template <class Lights, class Remove>
        void RemoveForgotten(const Lights& a_lights, Remove&& a_remove)
        {
            // backwards, the size read anew: a hook on the removal may take the light out of the array at once
            for (auto i = a_lights.size(); i-- > 0;) {
                if (i >= a_lights.size())
                    continue;
                const auto& light = a_lights[i];
                if (light && light->light && light->light->GetRefCount() == 1)
                    a_remove(light->light.get());
            }
        }

        inline void ProcessQueuedLights(RE::ShadowSceneNode* a_scene, RE::BSGeometryListCullingProcess* a_cullingProcess)
        {
            auto& scene = a_scene->GetRuntimeData();
            if (!scene.disableLightUpdate) {
                const RE::BSSpinLockGuard guard(scene.lightQueueLock);
                RemoveForgotten(scene.activeShadowLights, [&](RE::NiLight* a_light) { a_scene->RemoveLight(a_light); });
            }
            orig_ProcessQueuedLights.call<void>(a_scene, a_cullingProcess);
        }
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("ForgottenShadowLight: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(99701, 106335) };
        if (!REL::verify_code(target.address(), detail::kExpectedPrologue)) {
            logger::warn("ForgottenShadowLight: unexpected bytes at {:X}, skipped"sv, target.address());
            return;
        }

        detail::orig_ProcessQueuedLights = safetyhook::create_inline(target.address(), detail::ProcessQueuedLights);
        if (!detail::orig_ProcessQueuedLights) {
            logger::error("ForgottenShadowLight: the light pass could not be hooked"sv);
            return;
        }
        EF_INSTALLED("ForgottenShadowLight"sv, "installed forgotten shadow light fix"sv);
    }
}
