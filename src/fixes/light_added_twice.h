#pragma once

#include "installed_fixes.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace Fixes::LightAddedTwice
{
    // Effects ask the scene for their light each update and add it again when it is not there, but one made this frame still waits in
    // the queue. This way of adding always files a plain light, so a shadow light added again stands in both lists of the scene.
    namespace detail
    {
        inline constexpr std::array<std::uint8_t, 11> kExpectedPrologue{ 0x48, 0x8B, 0xC4, 0x48, 0x83, 0xEC, 0x58, 0xF3, 0x0F, 0x10, 0x0D };

        inline safetyhook::InlineHook orig_AddLight;

        // a light that waits for its removal too is gone after the next pass, so it does not count
        template <class Lights>
        auto FindQueued(const Lights& a_added, const Lights& a_removed, const RE::NiLight* a_light)
        {
            const auto found = std::ranges::find_if(a_added, [&](const auto& a_entry) {
                return a_entry && a_entry->light.get() == a_light && std::ranges::find(a_removed, a_entry) == a_removed.end();
            });
            return found != a_added.end() ? found->get() : nullptr;
        }

        inline RE::BSLight* AddLight(RE::ShadowSceneNode* a_scene, RE::NiLight* a_light, bool a_dynamic)
        {
            if (a_light) {
                auto&                     scene = a_scene->GetRuntimeData();
                const RE::BSSpinLockGuard guard(scene.lightQueueLock);
                if (const auto queued = FindQueued(scene.lightQueueAdd, scene.lightQueueRemove, a_light))
                    return queued;
            }
            return orig_AddLight.call<RE::BSLight*>(a_scene, a_light, a_dynamic);
        }
    }

    inline void Install()
    {
        if (REL::Module::IsVR()) {
            logger::warn("LightAddedTwice: the light queue is not verified on VR, skipped"sv);
            return;
        }

        const REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(99691, 106325) };
        if (!REL::verify_code(target.address(), detail::kExpectedPrologue)) {
            logger::warn("LightAddedTwice: unexpected bytes at {:X}, skipped"sv, target.address());
            return;
        }

        detail::orig_AddLight = safetyhook::create_inline(target.address(), detail::AddLight);
        if (!detail::orig_AddLight) {
            logger::error("LightAddedTwice: the light add could not be hooked"sv);
            return;
        }
        EF_INSTALLED("LightAddedTwice"sv, "installed light added twice fix"sv);
    }
}
