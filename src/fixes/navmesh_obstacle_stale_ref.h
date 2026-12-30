#pragma once

#include "installed_fixes.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <string_view>

namespace Fixes::NavMeshObstacleStaleRef
{
    // The obstacle manager queues raw reference pointers without holding them, so an entry can outlive its reference
    // and the next call through its vtable crashes.
    namespace detail
    {
        inline constexpr auto kMinVRAddressLibrary = "0.311.0";

        inline constexpr std::array<std::uint8_t, 12> kPendingPrologueSE{ 0x40, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57, 0x48 };
        inline constexpr std::array<std::uint8_t, 14> kPendingPrologueAE{ 0x40, 0x53, 0x55, 0x56, 0x57, 0x41, 0x56, 0x48, 0x81, 0xEC, 0x10, 0x01, 0x00, 0x00 };
        inline constexpr std::array<std::uint8_t, 13> kDoorPrologue{ 0x48, 0x89, 0x4C, 0x24, 0x08, 0x55, 0x53, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55 };

        inline constexpr std::uint32_t kMaxLoggedDrops = 32;

        inline bool IsQueuedReferenceLive(RE::TESObjectREFR* a_ref, std::string_view a_queue)
        {
            const auto formID = a_ref ? a_ref->GetFormID() : 0;
            auto*      form = a_ref ? RE::TESForm::LookupByID(formID) : nullptr;
            if (form && form == a_ref && form->AsReference())
                return true;

            static std::atomic_uint32_t logged{ 0 };
            if (logged.fetch_add(1) < kMaxLoggedDrops) {
                logger::warn("navmesh obstacle stale reference: dropped {} entry {:X} (form {:08X}, vtable {:X}, form type at that ID {})"sv,
                    a_queue,
                    reinterpret_cast<std::uintptr_t>(a_ref),
                    formID,
                    a_ref ? *reinterpret_cast<const std::uintptr_t*>(a_ref) : 0,
                    form ? static_cast<std::int32_t>(form->GetFormType()) : -1);
            }
            return false;
        }

        // Both callers of the hooked functions hold the manager's write lock.
        inline void Prune(RE::BSTArray<RE::TESObjectREFR*>& a_refs, std::string_view a_queue)
        {
            for (auto it = a_refs.begin(); it != a_refs.end();) {
                if (IsQueuedReferenceLive(*it, a_queue))
                    ++it;
                else
                    it = a_refs.erase(it);
            }
        }

        inline SafetyHookInline orig_AddObstaclesForPendingRefs;
        inline SafetyHookInline orig_ProcessDoorCloseRequests;

        // unsafe_call: call() would hold the hook's mutex across the engine function.
        inline void AddObstaclesForPendingRefs(RE::NavMeshObstacleManager* a_this)
        {
            Prune(a_this->pendingRefs, "pending"sv);
            orig_AddObstaclesForPendingRefs.unsafe_call<void>(a_this);
        }

        inline void ProcessDoorCloseRequests(RE::NavMeshObstacleManager* a_this)
        {
            Prune(a_this->pendingDoorRefs, "door"sv);
            orig_ProcessDoorCloseRequests.unsafe_call<void>(a_this);
        }
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("navmesh obstacle stale reference guard: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const REL::Relocation<std::uintptr_t> pending{ RELOCATION_ID(29627, 30459) };  // AddObstaclesForPendingRefs
        const REL::Relocation<std::uintptr_t> door{ RELOCATION_ID(29639, 30472) };     // ProcessDoorCloseRequests

        const bool pendingMatches = REL::Module::IsAE() ?
                                        REL::verify_code(pending.address(), detail::kPendingPrologueAE) :
                                        REL::verify_code(pending.address(), detail::kPendingPrologueSE);
        if (!pendingMatches || !REL::verify_code(door.address(), detail::kDoorPrologue)) {
            logger::warn("navmesh obstacle stale reference guard: unexpected function prologue, skipped"sv);
            return;
        }

        detail::orig_AddObstaclesForPendingRefs = safetyhook::create_inline(pending.address(), detail::AddObstaclesForPendingRefs);
        detail::orig_ProcessDoorCloseRequests = safetyhook::create_inline(door.address(), detail::ProcessDoorCloseRequests);
        if (!detail::orig_AddObstaclesForPendingRefs || !detail::orig_ProcessDoorCloseRequests) {
            logger::warn("navmesh obstacle stale reference guard: hook creation failed"sv);
            return;
        }

        EF_INSTALLED("NavMeshObstacleStaleRef"sv, "installed navmesh obstacle stale reference guard"sv);
    }
}
