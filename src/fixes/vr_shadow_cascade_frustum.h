#pragma once

#include "detail/vr_shadow_cascade_frustum.h"
#include "installed_fixes.h"

#include <array>
#include <cstring>

// UpdateCamera fits the sun cascades to the frustum's right and top edges only, so an asymmetric HMD
// frustum loses the bottom of the view; the hook passes it a copy of the camera with a widened frustum.

namespace Fixes::VRShadowCascadeFrustum
{
    namespace detail
    {
        inline constexpr std::size_t    kUpdateCameraSlot = 0x10;
        inline constexpr std::ptrdiff_t kViewFrustumOffsetVR = 0x1CC;
        inline constexpr std::size_t    kCameraCopySize = kViewFrustumOffsetVR + sizeof(RE::NiFrustum);

        struct UpdateCamera
        {
            static bool thunk(RE::BSShadowDirectionalLight* a_light, const RE::NiCamera* a_camera)
            {
                if (!a_camera)
                    return func(a_light, a_camera);

                alignas(16) std::array<std::byte, kCameraCopySize> copy;
                std::memcpy(copy.data(), a_camera, copy.size());

                RE::NiFrustum frustum;
                std::memcpy(&frustum, copy.data() + kViewFrustumOffsetVR, sizeof(frustum));
                frustum = Symmetrize(frustum);
                std::memcpy(copy.data() + kViewFrustumOffsetVR, &frustum, sizeof(frustum));

                return func(a_light, reinterpret_cast<const RE::NiCamera*>(copy.data()));
            }

            static inline REL::Relocation<decltype(thunk)> func;
        };
    }

    inline void Install()
    {
        if (!REL::Module::IsVR())
            return;

        REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_BSShadowDirectionalLight[0] };
        REL::Relocation<std::uintptr_t> expected{ RELOCATION_ID(101499, 108496) };
        const auto                      target = reinterpret_cast<const std::uintptr_t*>(vtable.address())[detail::kUpdateCameraSlot];
        if (target != expected.address()) {
            logger::warn("VR shadow cascade frustum fix: unexpected UpdateCamera target, skipped"sv);
            return;
        }

        detail::UpdateCamera::func = vtable.write_vfunc(detail::kUpdateCameraSlot, detail::UpdateCamera::thunk);

        EF_INSTALLED("VRShadowCascadeFrustum"sv, "installed VR shadow cascade frustum fix"sv);
    }
}
