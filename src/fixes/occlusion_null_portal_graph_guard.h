#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstddef>
#include <cstdint>

// TestPortalGraphOcclusionShapes walks `portalGraph->occlusionShapes` without checking the graph, which is
// null between ShadowSceneNode::ResetScene(null) and the restoring call during a cell change.
namespace Fixes::OcclusionNullPortalGraphGuard
{
    namespace detail
    {
        inline constexpr std::uintptr_t kOcclusionShapesOffset = 0x10;
        inline constexpr std::size_t    kPatchSize = 7;
        inline constexpr std::size_t    kBranchSize = 5;
        inline constexpr std::size_t    kTrailingNopSize = kPatchSize - kBranchSize;
        inline constexpr auto           kMinVRAddressLibrary = "0.276.0";

        inline constexpr std::uint8_t kExpectedLoadViaR8[kPatchSize] = { 0x49, 0x8B, 0x70, 0x10, 0x48, 0x85, 0xF6 };
        inline constexpr std::uint8_t kExpectedLoadViaR9[kPatchSize] = { 0x49, 0x8B, 0x71, 0x10, 0x48, 0x85, 0xF6 };
        inline constexpr std::uint8_t kExpectedEmptyListExit[] = { 0x0F, 0x84 };

        struct Site
        {
            std::uintptr_t idSE;
            std::uintptr_t idAE;
            std::uintptr_t offset;
            bool           graphInR9;
            bool           presentOnSE;
        };

        inline constexpr std::array kSites{
            Site{ 99787, 106434, 0x27, true, true },
            Site{ 0, 106433, 0x28, false, false },
        };

        struct NullGraphGuardPatch final : Xbyak::CodeGenerator
        {
            NullGraphGuardPatch(bool a_graphInR9, std::uintptr_t a_resume)
            {
                const auto& graph = a_graphInR9 ? r9 : r8;
                test(graph, graph);
                jnz("load");
                xor_(esi, esi);
                jmp(ptr[rip]);
                dq(a_resume);
                L("load");
                mov(rsi, ptr[graph + kOcclusionShapesOffset]);
                test(rsi, rsi);
                jmp(ptr[rip]);
                dq(a_resume);
            }
        };
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("occlusion null portal graph guard: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const bool  isAE = REL::Module::IsAE();
        auto&       trampoline = SKSE::GetTrampoline();
        std::size_t installed = 0;

        for (const auto& site : detail::kSites) {
            if (!isAE && !site.presentOnSE)
                continue;

            const REL::Relocation<std::uintptr_t> function{ RELOCATION_ID(site.idSE, site.idAE) };
            const auto                            patchAddress = function.address() + site.offset;
            const auto*                           expectedLoad = site.graphInR9 ? detail::kExpectedLoadViaR9 : detail::kExpectedLoadViaR8;

            if (!REL::verify_code(patchAddress, expectedLoad, detail::kPatchSize) ||
                !REL::verify_code(patchAddress + detail::kPatchSize, detail::kExpectedEmptyListExit)) {
                logger::warn("occlusion null portal graph guard: unexpected bytes at {:X}, skipping this site"sv, patchAddress);
                continue;
            }

            detail::NullGraphGuardPatch patch(site.graphInR9, patchAddress + detail::kPatchSize);
            patch.ready();

            REL::Relocation<std::uintptr_t>{ patchAddress }.write_branch<detail::kBranchSize>(trampoline.allocate(patch));
            REL::Relocation<std::uintptr_t>{ patchAddress + detail::kBranchSize }.write_fill(REL::NOP, detail::kTrailingNopSize);
            ++installed;
        }

        if (installed == 0) {
            logger::warn("occlusion null portal graph guard: no site matched, fix is inactive"sv);
            return;
        }

        EF_INSTALLED("OcclusionNullPortalGraphGuard"sv, "installed occlusion null portal graph guard"sv);
    }
}
