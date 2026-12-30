#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstdint>
#include <span>

namespace Fixes::NavMeshObstacleStaleRef
{
    // AddObstaclesForPendingRefs keeps raw reference pointers without holding them, so one can be freed while pending
    // and the call through its vtable crashes.
    namespace detail
    {
        inline constexpr auto kMinVRAddressLibrary = "0.311.0";

        struct Site
        {
            std::ptrdiff_t               load;     // from the function start
            std::ptrdiff_t               discard;  // the game's own removal of the current entry
            std::array<std::uint8_t, 13> loadCode;
            std::size_t                  loadSize;
            std::array<std::uint8_t, 4>  discardCode;
            std::int32_t                 taskSlot;  // stack slot the discard path releases
        };

        // SE 1.5.97 and VR 1.4.15: mov r15, [rbx]; xor edi, edi; mov [rsp+28h], rdi
        inline constexpr Site kSiteSE{ 0x50, 0xC2, { 0x4C, 0x8B, 0x3B, 0x33, 0xFF, 0x48, 0x89, 0x7C, 0x24, 0x28 }, 10,
            { 0x48, 0x89, 0x5D, 0x68 }, 0x28 };

        // AE: mov r14, [rbx]; xor edi, edi; mov [rsp+150h], rdi
        inline constexpr Site kSiteAE{ 0x44, 0xC7, { 0x4C, 0x8B, 0x33, 0x33, 0xFF, 0x48, 0x89, 0xBC, 0x24, 0x50, 0x01, 0x00, 0x00 }, 13,
            { 0x48, 0x8B, 0x55, 0x40 }, 0x150 };

        inline constexpr std::size_t kPatchSize = 5;

        inline bool IsLiveReference(const RE::TESObjectREFR* a_ref)
        {
            const auto formID = a_ref->GetFormID();
            if (RE::TESForm::LookupByID(formID) == a_ref)
                return true;

            logger::warn("navmesh obstacle stale reference: dropped pending entry {:X} (form {:08X})"sv,
                reinterpret_cast<std::uintptr_t>(a_ref), formID);
            return false;
        }

        struct Patch final : Xbyak::CodeGenerator
        {
            Patch(bool a_ae, const Site& a_site, std::uintptr_t a_resume, std::uintptr_t a_discard)
            {
                Xbyak::Label stale;
                const auto&  ref = a_ae ? r14 : r15;

                mov(ref, ptr[rbx]);
                xor_(edi, edi);
                mov(rcx, ref);
                sub(rsp, 0x20);
                mov(rax, reinterpret_cast<std::uintptr_t>(&IsLiveReference));
                call(rax);
                add(rsp, 0x20);
                test(al, al);
                jz(stale);
                jmp(ptr[rip]);
                dq(a_resume);

                L(stale);
                mov(qword[rsp + a_site.taskSlot], rdi);  // no task was taken for this entry
                jmp(ptr[rip]);
                dq(a_discard);
            }
        };
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("navmesh obstacle stale reference guard: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const bool  isAE = REL::Module::IsAE();
        const auto& site = isAE ? detail::kSiteAE : detail::kSiteSE;

        const REL::Relocation<std::uintptr_t> func{ RELOCATION_ID(29627, 30459) };  // AddObstaclesForPendingRefs
        const auto                            load = func.address() + site.load;
        const auto                            discard = func.address() + site.discard;
        if (!REL::verify_code(load, site.loadCode.data(), site.loadSize) ||
            !REL::verify_code(discard, site.discardCode)) {
            logger::warn("navmesh obstacle stale reference guard: unexpected bytes in AddObstaclesForPendingRefs, skipped"sv);
            return;
        }

        detail::Patch patch(isAE, site, load + detail::kPatchSize, discard);
        patch.ready();

        REL::Relocation<std::uintptr_t>{ load }.write_branch<detail::kPatchSize>(SKSE::GetTrampoline().allocate(patch));

        EF_INSTALLED("NavMeshObstacleStaleRef"sv, "installed navmesh obstacle stale reference guard"sv);
    }
}
