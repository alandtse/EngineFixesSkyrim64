#pragma once

#include "installed_fixes.h"

namespace Fixes::NavMeshObstacleNullGuard
{
    // RelinkPortalEdges reads a neighbouring task's working clone before testing it for null; the clone is missing
    // when the task could not load its navmesh.
    namespace detail
    {
        constexpr std::uint32_t kTaskClone = 0x38;
        constexpr std::uint32_t kCloneTriangleCount = 0x38;

        struct Site
        {
            std::uintptr_t load;    // from the function start
            std::uintptr_t resume;  // first instruction after the replaced ones
            std::uintptr_t fail;    // the game's own size-check failure path
            std::size_t    size;
            std::uint8_t   code[17];
        };

        // SE 1.5.97 and VR 1.4.15: mov ecx, [rax+38]; movzx eax, r15w; cmp eax, ecx; jnc
        constexpr Site kSitesSE[] = {
            { 0x6BC, 0x6C3, 0x70E, 11, { 0x8B, 0x48, 0x38, 0x41, 0x0F, 0xB7, 0xC7, 0x3B, 0xC1, 0x73, 0x47 } },
            { 0xD20, 0xD27, 0xD7C, 11, { 0x8B, 0x48, 0x38, 0x41, 0x0F, 0xB7, 0xC7, 0x3B, 0xC1, 0x73, 0x51 } },
        };

        // AE: mov rdx, [rdi+38]; movzx eax, r15w; cmp eax, [rdx+38]; jnc
        constexpr Site kSitesAE[] = {
            { 0xAE4, 0xAEF, 0x7AE, 17, { 0x48, 0x8B, 0x57, 0x38, 0x41, 0x0F, 0xB7, 0xC7, 0x3B, 0x42, 0x38, 0x0F, 0x83, 0xB9, 0xFC, 0xFF, 0xFF } },
            { 0x112C, 0x1137, 0xDDE, 17, { 0x48, 0x8B, 0x57, 0x38, 0x41, 0x0F, 0xB7, 0xC7, 0x3B, 0x42, 0x38, 0x0F, 0x83, 0xA1, 0xFC, 0xFF, 0xFF } },
        };

        struct Patch final : Xbyak::CodeGenerator
        {
            Patch(bool a_ae, std::uintptr_t a_resume, std::uintptr_t a_fail)
            {
                Xbyak::Label fail;

                if (a_ae) {
                    mov(rdx, ptr[rdi + kTaskClone]);
                    movzx(eax, r15w);
                    test(rdx, rdx);
                    jz(fail);
                    cmp(eax, dword[rdx + kCloneTriangleCount]);  // flags are consumed by the jnc at a_resume
                } else {
                    test(rax, rax);  // rax = clone, loaded just before the patch site
                    jz(fail);
                    mov(ecx, dword[rax + kCloneTriangleCount]);
                    movzx(eax, r15w);
                }
                jmp(ptr[rip]);
                dq(a_resume);

                L(fail);
                jmp(ptr[rip]);
                dq(a_fail);
            }
        };
    }

    inline void Install()
    {
        REL::Relocation<std::uintptr_t> func{ RELOCATION_ID(29635, 30468) };  // NavMeshObstacleManager::RelinkPortalEdges

        const bool                          isAE = REL::Module::IsAE();
        const std::span<const detail::Site> sites = isAE ? std::span{ detail::kSitesAE } : std::span{ detail::kSitesSE };

        std::size_t installed = 0;
        for (const auto& site : sites) {
            const auto address = func.address() + site.load;
            if (!REL::verify_code(address, site.code, site.size)) {
                logger::warn("NavMesh obstacle null guard: unexpected bytes at func+{:#x} (signature mismatch or another plugin already patched it), skipping"sv, site.load);
                continue;
            }

            detail::Patch p(isAE, func.address() + site.resume, func.address() + site.fail);
            p.ready();

            auto& trampoline = SKSE::GetTrampoline();
            REL::Relocation<std::uintptr_t>{ address }.write_branch<6>(trampoline.allocate(p));
            ++installed;
        }

        if (installed == 0)
            return;

        EF_INSTALLED("NavMeshObstacleNullGuard"sv, "installed NavMesh obstacle-task null clone guard"sv);
    }
}
