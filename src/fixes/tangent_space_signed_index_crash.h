#pragma once

#include "installed_fixes.h"

namespace Fixes::TangentSpaceSignedIndexCrash
{
    // The tangent builder reads 16-bit vertex indices as signed, writing outside its buffer from 32768 vertices,
    // and counts vertices in 16 bits, so it never returns above 65535.
    namespace detail
    {
        struct Site
        {
            std::uintptr_t offset;  // from the function start
            std::size_t    size;
            std::uint8_t   expected[4];
            std::uint8_t   patched[4];
        };

        // SE 1.5.97 and VR 1.4.15
        constexpr Site kSitesSE[] = {
            { 0xDB, 4, { 0x48, 0x0F, 0xBF, 0xD0 }, { 0x48, 0x0F, 0xB7, 0xD0 } },   // movsx -> movzx rdx, ax
            { 0xE3, 4, { 0x49, 0x0F, 0xBF, 0xC1 }, { 0x49, 0x0F, 0xB7, 0xC1 } },   // movsx -> movzx rax, r9w
            { 0xE7, 4, { 0x48, 0x0F, 0xBF, 0xC9 }, { 0x48, 0x0F, 0xB7, 0xC9 } },   // movsx -> movzx rcx, cx
            { 0x2C0, 4, { 0x41, 0x0F, 0xB7, 0xC1 }, { 0x44, 0x89, 0xC8, 0x90 } },  // movzx eax, r9w -> mov eax, r9d
            { 0x4B2, 4, { 0x66, 0x41, 0xFF, 0xC1 }, { 0x90, 0x41, 0xFF, 0xC1 } },  // inc r9w -> inc r9d
            { 0x4B6, 4, { 0x41, 0x0F, 0xB7, 0xC1 }, { 0x44, 0x89, 0xC8, 0x90 } },  // movzx eax, r9w -> mov eax, r9d
        };

        constexpr Site kSitesAE[] = {
            { 0xE9, 4, { 0x49, 0x0F, 0xBF, 0xD0 }, { 0x49, 0x0F, 0xB7, 0xD0 } },  // movsx -> movzx rdx, r8w
            { 0xF1, 4, { 0x49, 0x0F, 0xBF, 0xC1 }, { 0x49, 0x0F, 0xB7, 0xC1 } },  // movsx -> movzx rax, r9w
            { 0xF5, 4, { 0x49, 0x0F, 0xBF, 0xCA }, { 0x49, 0x0F, 0xB7, 0xCA } },  // movsx -> movzx rcx, r10w
            { 0x2D0, 3, { 0x0F, 0xB7, 0xC3 }, { 0x89, 0xD8, 0x90 } },             // movzx eax, bx -> mov eax, ebx
            { 0x4A2, 3, { 0x66, 0xFF, 0xC3 }, { 0x90, 0xFF, 0xC3 } },             // inc bx -> inc ebx
            { 0x4AA, 3, { 0x0F, 0xB7, 0xC3 }, { 0x89, 0xD8, 0x90 } },             // movzx eax, bx -> mov eax, ebx
        };
    }

    inline void Install()
    {
        // VR by offset: the id is not in a released VR address library
        REL::Relocation<std::uintptr_t> func{ REL::VariantID(75676, 77482, 0xDCC890) };

        const std::span<const detail::Site> sites = REL::Module::IsAE() ? std::span{ detail::kSitesAE } : std::span{ detail::kSitesSE };

        for (const auto& site : sites) {
            if (!REL::verify_code(func.address() + site.offset, site.expected, site.size)) {
                logger::warn("tangent space signed index crash fix: unexpected bytes at func+{:#x} (signature mismatch or another plugin already patched it), skipping"sv, site.offset);
                return;
            }
        }

        for (const auto& site : sites)
            REL::safe_write(func.address() + site.offset, site.patched, site.size);

        EF_INSTALLED("TangentSpaceSignedIndexCrash"sv, "installed tangent space signed index crash fix"sv);
    }
}
