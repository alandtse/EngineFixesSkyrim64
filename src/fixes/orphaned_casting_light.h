#pragma once

#include "installed_fixes.h"
#include "util.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <span>
#include <utility>

namespace Fixes::OrphanedCastingLight
{
    // A character whose 3D goes mid-cast leaves its casting light in the scene, and a caster that casts again overwrites the old
    // light with no call to the scene: nothing is left that would take either out.
    namespace detail
    {
        // the node is compared, never followed: by the time the task runs another thread may be freeing it
        struct NotedLight
        {
            RE::NiPointer<RE::BSLight> light;
            const RE::NiNode*          under{ nullptr };
        };
        using Noted = std::array<NotedLight, 4>;

        constexpr std::size_t kSet3DSlot = 0x6C;
        constexpr auto        kMinVRAddressLibrary = "0.326.0";

        inline std::atomic<bool> saveLoading{ false };

        // RemoveLight(NiLight*) looks through the active lists only, so a light still waiting to be added goes by its BSLight
        inline void TakeOff(RE::ShadowSceneNode* a_scene, const RE::NiPointer<RE::BSLight>& a_light)
        {
            bool active = false;
            {
                auto&                     data = a_scene->GetRuntimeData();
                const RE::BSSpinLockGuard guard(data.lightQueueLock);
                const auto                is = [&](const auto& a_one) { return a_one.get() == a_light.get(); };
                const auto                in = [&](const auto& a_list) { return std::ranges::any_of(a_list, is); };
                // the engine can empty its removal queue alone (106336): an entry left in the add queue would bring the light back
                for (auto it = std::ranges::find_if(data.lightQueueAdd, is); it != data.lightQueueAdd.end(); it = std::ranges::find_if(data.lightQueueAdd, is))
                    data.lightQueueAdd.erase(it);
                if (in(data.lightQueueRemove))
                    return;
                active = in(data.activeLights) || in(data.activeShadowLights);
            }
            if (auto* light = a_light->light.get(); light && active)
                a_scene->RemoveLight(light);
            else
                a_scene->RemoveLight(a_light);
        }

        // Any thread. a_light is only compared, since its caster may be letting go of it; the reference is taken in the scene's
        // own lists under their lock. Null: the scene has no such light.
        inline RE::NiPointer<RE::BSLight> HeldByScene(const RE::BSLight* a_light)
        {
            RE::NiPointer<RE::BSLight> held;
            auto*                      scene = a_light ? RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0] : nullptr;
            if (!scene)
                return held;
            auto&                     data = scene->GetRuntimeData();
            const RE::BSSpinLockGuard guard(data.lightQueueLock);
            const auto                look = [&](const auto& a_list) {
                const auto it = std::ranges::find_if(a_list, [&](const auto& a_one) { return static_cast<const RE::BSLight*>(a_one.get()) == a_light; });
                if (!held && it != a_list.end())
                    held.reset(it->get());
            };
            look(data.activeLights);
            look(data.activeShadowLights);
            look(data.lightQueueAdd);
            return held;
        }

        // on another node since the 3D went: it is some other caster's or object's light now
        inline bool HungElsewhere(const NotedLight& a_noted)
        {
            const auto* light = a_noted.light->light.get();
            return light && light->parent && light->parent != a_noted.under;
        }

        // Runs as an SKSE task. The game drains that queue only where no caster is updated: at the end of Main::Update (36564+0xB9C)
        // and in its Post process job (39092), which starts after Combat and magic (39065) has ended.
        inline void PutOut(const RE::NiPointer<RE::Character>& a_actor, const Noted& a_noted)
        {
            auto* scene = RE::BSShaderManager::State::GetSingleton().shadowSceneNode[0];
            if (!scene)
                return;

            // no actor: its 3D went in its own destructor, so only the noted lights are left to look at
            const std::span<RE::ActorMagicCaster* const> casters = a_actor ? std::span<RE::ActorMagicCaster* const>(a_actor->GetActorRuntimeData().magicCasters) : std::span<RE::ActorMagicCaster* const>{};
            std::array<const RE::BSLight*, 4>            takenOff{};
            if (a_actor && !a_actor->Is3DLoaded()) {
                for (std::size_t i = 0; auto* caster : casters) {
                    if (caster && caster->light) {
                        TakeOff(scene, caster->light);
                        if (i < takenOff.size())
                            takenOff[i++] = caster->light.get();
                        caster->light.reset();
                    }
                }
            }

            // the light itself, or a new one made for the same NiLight: the removal goes by NiLight and would put the new cast out
            const auto held = [&](const RE::BSLight* a_light) {
                return std::ranges::any_of(casters, [&](const RE::ActorMagicCaster* a_caster) {
                    const auto* own = a_caster ? a_caster->light.get() : nullptr;
                    return own && (own == a_light || (own->light && own->light == a_light->light));
                });
            };
            for (std::size_t n = 0; n < a_noted.size(); ++n) {
                const auto* noted = a_noted[n].light.get();
                const bool  repeat = std::ranges::any_of(std::span(a_noted).first(n), [&](const NotedLight& a_one) { return a_one.light.get() == noted; });
                if (!noted || repeat || held(noted) || std::ranges::find(takenOff, noted) != takenOff.end())
                    continue;
                bool found = false;
                {
                    auto&                     data = scene->GetRuntimeData();
                    const RE::BSSpinLockGuard guard(data.lightQueueLock);
                    const auto                in = [&](const auto& a_list) { return std::ranges::any_of(a_list, [&](const auto& a_one) { return static_cast<const RE::BSLight*>(a_one.get()) == noted; }); };
                    found = in(data.activeLights) || in(data.activeShadowLights) || in(data.lightQueueAdd);
                }
                if (found && !HungElsewhere(a_noted[n]))
                    TakeOff(scene, a_noted[n].light);
            }
        }

        struct Set3D
        {
            static void thunk(RE::Character* a_this, RE::NiAVObject* a_object, bool a_queue3DTasks)
            {
                func(a_this, a_object, a_queue3DTasks);
                if (a_object || !a_this || saveLoading.load(std::memory_order_acquire))
                    return;

                static std::atomic<bool> told{ false };
                try {
                    // held until the task runs, so no other light can take one's address meanwhile
                    Noted noted{};
                    bool  any = false;
                    for (std::size_t i = 0; const auto* caster : a_this->GetActorRuntimeData().magicCasters) {
                        if (caster && i < noted.size()) {
                            any = any || caster->light;
                            auto        held = HeldByScene(caster->light.get());
                            const auto* light = held ? held->light.get() : nullptr;
                            noted[i++] = { std::move(held), light ? light->parent : nullptr };
                        }
                    }
                    if (!any)
                        return;
                    // the destructor calls Set3D(nullptr) at a count of zero (37176+0x2ED): a reference taken then would delete it twice
                    RE::NiPointer<RE::Character> actor;
                    if (a_this->QRefCount() != 0)
                        actor.reset(a_this);
                    if (const auto* tasks = SKSE::GetTaskInterface()) {
                        tasks->AddTask([actor, noted]() {
                            if (saveLoading.load(std::memory_order_acquire))
                                return;
                            static std::atomic<bool> toldTask{ false };
                            try {
                                PutOut(actor, noted);
                            } catch (...) {
                                util::LogErrorOnce(toldTask, "OrphanedCastingLight"sv, "putting out a casting light threw; it was left as it was"sv);
                            }
                        });
                    }
                } catch (...) {
                    util::LogErrorOnce(told, "OrphanedCastingLight"sv, "a casting light could not be noted as its body went; it was left as it was"sv);
                }
            }

            static inline REL::Relocation<decltype(thunk)> func;
        };
    }

    inline void OnPreLoadGame() noexcept { detail::saveLoading.store(true, std::memory_order_release); }
    inline void OnPostLoadGame() noexcept { detail::saveLoading.store(false, std::memory_order_release); }

    inline void Install()
    {
        static std::atomic<bool> installed{ false };
        if (installed.exchange(true)) {
            logger::warn("OrphanedCastingLight: install ran a second time, skipped"sv);
            return;
        }

        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("OrphanedCastingLight: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }
        const auto version = REL::Module::get().version();
        if (version != REL::Version{ 1, 5, 97, 0 } && version != REL::Version{ 1, 4, 15, 0 } && version != REL::Version{ 1, 6, 1170, 0 } && version != REL::Version{ 1, 7, 104, 0 }) {
            logger::warn("OrphanedCastingLight: Character's Set3D slot is not verified on {}, skipped"sv, version.string("."));
            return;
        }

        REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_Character[0] };
        const auto                      expected = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(36199, 37178) }.address();
        const auto                      current = reinterpret_cast<const std::uintptr_t*>(vtable.address())[detail::kSet3DSlot];
        const auto [moduleBase, moduleEnd] = util::GetModuleImageBounds();
        const bool hookedElsewhere = current != expected && current != 0 && (current < moduleBase || current >= moduleEnd);
        if (current != expected && !hookedElsewhere) {
            logger::warn("OrphanedCastingLight: Character's Set3D slot holds an unexpected function, skipped"sv);
            return;
        }
        if (hookedElsewhere)
            logger::info("OrphanedCastingLight: Character's Set3D slot is already hooked by another module, chained after it"sv);

        detail::Set3D::func = vtable.write_vfunc(detail::kSet3DSlot, detail::Set3D::thunk);
        EF_INSTALLED("OrphanedCastingLight"sv, "installed orphaned casting light fix"sv);
    }
}
