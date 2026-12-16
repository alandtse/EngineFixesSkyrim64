#pragma once

#include <cstddef>
#include <cstdint>
#include <xbyak/xbyak.h>

namespace Fixes::VRShadowCascadeFrustum::detail
{
    inline constexpr std::ptrdiff_t kCameraOrthoOffset = 0x1E4;
    inline constexpr std::ptrdiff_t kLocalFrustumOffset = 0xF8;
    inline constexpr std::uint32_t  kSignBit = 0x80000000;

    /**
     * Replaces UpdateCamera's store of the left, right, top and bottom edges (in XMM0) to its stack copy
     * with the symmetric (-r, r, t, -t), r = max(right, -left), t = max(top, -bottom); orthographic
     * frustums are stored unchanged. Clobbers only XMM0, XMM1 and flags, all dead at the site.
     */
    class SymmetrizeStub final : public Xbyak::CodeGenerator
    {
    public:
        explicit SymmetrizeStub(std::uintptr_t a_resume) :
            CodeGenerator(256)
        {
            Xbyak::Label store;

            cmp(byte[rdx + kCameraOrthoOffset], 0);
            jne(store);

            push(rax);
            mov(eax, kSignBit);
            movd(xmm1, eax);
            pshufd(xmm1, xmm1, 0x00);
            xorps(xmm1, xmm0);
            shufps(xmm1, xmm1, 0xB1);
            maxps(xmm0, xmm1);
            shufps(xmm0, xmm0, 0xA5);
            movd(xmm1, eax);
            pshufd(xmm1, xmm1, 0x24);
            xorps(xmm0, xmm1);
            pop(rax);

            L(store);
            movups(ptr[rbp + kLocalFrustumOffset], xmm0);
            jmp(ptr[rip]);
            dq(a_resume);
        }
    };
}
