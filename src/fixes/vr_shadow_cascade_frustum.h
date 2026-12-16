#pragma once

#include "detail/vr_shadow_cascade_frustum.h"
#include "installed_fixes.h"

#include <array>
#include <cstring>

// UpdateCamera fits the sun cascades to the frustum's right and top edges only, so an asymmetric HMD
// frustum loses the bottom of the view; the patch widens the engine's stack copy of the frustum.

namespace Fixes::VRShadowCascadeFrustum
{
    namespace detail
    {
        inline constexpr std::size_t    kUpdateCameraSlot = 0x10;
        inline constexpr std::uintptr_t kUpdateCameraRVA = 0x13574F0;
        inline constexpr std::size_t    kLoadOffset = 0x88;
        inline constexpr std::size_t    kStoreOffset = 0x8F;
        inline constexpr std::size_t    kStoreLength = 7;

        // MOVUPS XMM0,[RDX+0x1CC] ; MOVUPS [RBP+0xF8],XMM0
        inline constexpr std::array<std::uint8_t, 14> kExpectedBytes{
            0x0F, 0x10, 0x82, 0xCC, 0x01, 0x00, 0x00,
            0x0F, 0x11, 0x85, 0xF8, 0x00, 0x00, 0x00
        };

        inline bool SiteMatches(std::uintptr_t a_function)
        {
            return std::memcmp(reinterpret_cast<const void*>(a_function + kLoadOffset), kExpectedBytes.data(), kExpectedBytes.size()) == 0;
        }
    }

    inline void Install()
    {
        if (!REL::Module::IsVR())
            return;

        REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_BSShadowDirectionalLight[0] };
        const auto                      updateCamera = reinterpret_cast<const std::uintptr_t*>(vtable.address())[detail::kUpdateCameraSlot];
        if (updateCamera != REL::Offset{ detail::kUpdateCameraRVA }.address()) {
            logger::warn("VR shadow cascade frustum fix: unexpected UpdateCamera target, skipped"sv);
            return;
        }

        if (!detail::SiteMatches(updateCamera)) {
            logger::warn("VR shadow cascade frustum fix: unexpected bytes at the frustum copy, skipped"sv);
            return;
        }

        REL::Relocation<std::uintptr_t> store{ updateCamera + detail::kStoreOffset };
        detail::SymmetrizeStub          stub(store.address() + detail::kStoreLength);
        stub.ready();

        auto& trampoline = SKSE::GetTrampoline();
        store.write_branch<5>(trampoline.allocate(stub));

        EF_INSTALLED("VRShadowCascadeFrustum"sv, "installed VR shadow cascade frustum fix"sv);
    }
}
