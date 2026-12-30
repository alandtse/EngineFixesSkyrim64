#pragma once

#include "installed_fixes.h"

namespace Fixes::SkinTintFlagWithoutColor
{
    // For a mesh with the kFaceGenRGBTint flag, the game writes the skin color to material+0xA0 and the renderer reads it back, both
    // without checking the material. The default material ends at 0xA0, so the color lands on the next heap block.
    namespace detail
    {
        inline constexpr std::uint8_t kExpectedPrologue[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x56, 0x41, 0x57, 0x48, 0x81, 0xEC, 0xF0, 0x00, 0x00, 0x00 };

        inline SafetyHookInline orig_ApplySlotTextureSetToGeometry;

        inline bool HasTintColor(const RE::BSShaderMaterial* a_material)
        {
            const auto feature = a_material->GetFeature();
            return feature == RE::BSShaderMaterial::Feature::kFaceGenRGBTint || feature == RE::BSShaderMaterial::Feature::kHairTint;
        }

        inline bool ApplySlotTextureSetToGeometry(void* a_this, RE::NiAVObject* a_object)
        {
            const auto geometry = a_object ? a_object->AsGeometry() : nullptr;
            const auto shader = geometry ? geometry->lightingShaderProp_cast() : nullptr;
            if (shader && shader->material && shader->flags.any(RE::BSShaderProperty::EShaderPropertyFlag::kFaceGenRGBTint) && !HasTintColor(shader->material))
                shader->SetFlags(RE::BSShaderProperty::EShaderPropertyFlag8::kFaceGenRGBTint, false);

            return orig_ApplySlotTextureSetToGeometry.call<bool>(a_this, a_object);
        }
    }

    inline void Install()
    {
        const REL::Relocation<std::uintptr_t> target{ RELOCATION_ID(15561, 15739) };
        if (!REL::verify_code(target.address(), detail::kExpectedPrologue)) {
            logger::warn("skin tint flag without color fix: unexpected bytes at {:X}, skipping"sv, target.address());
            return;
        }

        detail::orig_ApplySlotTextureSetToGeometry = safetyhook::create_inline(target.address(), detail::ApplySlotTextureSetToGeometry);
        if (!detail::orig_ApplySlotTextureSetToGeometry) {
            logger::warn("skin tint flag without color fix: failed to hook {:X}, skipping"sv, target.address());
            return;
        }

        EF_INSTALLED("SkinTintFlagWithoutColor"sv, "installed skin tint flag without color fix"sv);
    }
}
