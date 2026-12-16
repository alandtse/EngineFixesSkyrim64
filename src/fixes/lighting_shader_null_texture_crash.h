#pragma once

#include "installed_fixes.h"

namespace Fixes::LightingShaderNullTextureCrash
{
    // SetupTexture dereferences its texture-pointer arg's +0x48 field before null-checking
    // the pointer itself; some SetupMaterial call sites pass it unguarded.
    namespace detail
    {
        inline constexpr std::uintptr_t kDisplacedBytes = 0x8;

        // MOV RAX,[RDX+0x48]; (MOV EDX,[R8+0x70] begins with 0x41)
        inline constexpr std::uint8_t kExpected[] = { 0x48, 0x8B, 0x42, 0x48, 0x41 };

        struct Patch final : Xbyak::CodeGenerator
        {
            Patch(std::uintptr_t a_resume)
            {
                test(rdx, rdx);
                jz("null");
                mov(rax, qword[rdx + 0x48]);  // re-run displaced load: rax = a_texture->rendererData
                jmp("cont");
                L("null");
                xor_(eax, eax);
                L("cont");
                mov(edx, dword[r8 + 0x70]);  // re-run displaced load: edx = a_material->textureClampMode
                jmp(ptr[rip]);
                dq(a_resume);
            }
        };
    }

    inline void Install()
    {
        REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(100587, 107329) };

        if (REL::verify_code(target.address(), detail::kExpected)) {
            detail::Patch p(target.address() + detail::kDisplacedBytes);
            p.ready();
            auto& trampoline = SKSE::GetTrampoline();
            target.write_branch<5>(trampoline.allocate(p));

            EF_INSTALLED("LightingShaderNullTextureCrash"sv, "installed lighting shader null texture crash fix"sv);
        } else {
            logger::warn("lighting shader null texture crash fix: unexpected bytes at patch site, skipping"sv);
        }
    }
}
