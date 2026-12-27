#pragma once

#include "installed_fixes.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <span>
#include <utility>

namespace Fixes::ScaleformDisplayObjectNullGuard
{
    namespace detail
    {
        constexpr auto                kMinVRAddressLibrary = "0.276.0";
        constexpr std::size_t         kCastOffset = 8;
        constexpr std::size_t         kCallSize = 5;
        constexpr std::size_t         kDereferenceOffset = 6;
        inline constexpr std::uint8_t kDereference[] = { 0x48, 0x8B, 0x01 };

        inline constexpr std::uint8_t kConversionVR[] = {
            0xE8, 0x9C, 0xD5, 0x01, 0x00, 0x48, 0x8B, 0xC8,
            0xE8, 0xD4, 0x38, 0x02, 0x00, 0xC7, 0x43, 0x08, 0x48, 0x00, 0x00, 0x00,
            0x4C, 0x8B, 0x80, 0xD0, 0x00, 0x00, 0x00
        };
        inline constexpr std::uint8_t kStoreTypeVR[] = { 0x89, 0x7B, 0x08, 0xE9, 0xAC, 0x01, 0x00, 0x00 };
        inline constexpr std::uint8_t kConversionAE[] = {
            0xE8, 0xFD, 0x38, 0x02, 0x00, 0x48, 0x8B, 0xC8,
            0xE8, 0x35, 0x9A, 0x02, 0x00, 0x41, 0xC7, 0x46, 0x08, 0x48, 0x00, 0x00, 0x00,
            0x4C, 0x8B, 0x80, 0xD0, 0x00, 0x00, 0x00
        };
        inline constexpr std::uint8_t kStoreTypeAE[] = { 0x41, 0x89, 0x5E, 0x08, 0xE9, 0xF3, 0x01, 0x00, 0x00 };

        struct Layout
        {
            REL::Version                  version;
            REL::ID                       anchor;
            std::size_t                   conversionOffset;
            std::size_t                   storeTypeOffset;
            std::span<const std::uint8_t> conversion;
            std::span<const std::uint8_t> storeType;

            constexpr bool IsVR() const { return version == SKSE::RUNTIME_VR_1_4_15; }
        };

        inline constexpr Layout kLayouts[] = {
            // The converter has no released VR ID. GRefCountNTSImpl::Release precedes it.
            { SKSE::RUNTIME_VR_1_4_15, REL::ID(80178), 0x71F, 0x5AD, kConversionVR, kStoreTypeVR },
            { SKSE::RUNTIME_SSE_1_6_1170, REL::ID(82214), 0x25E, 0xA5, kConversionAE, kStoreTypeAE }
        };

        constexpr const Layout* LayoutFor(REL::Version a_version)
        {
            for (const auto& layout : kLayouts)
                if (layout.version == a_version)
                    return &layout;
            return nullptr;
        }

        struct Site
        {
            std::uintptr_t call;
            std::uintptr_t cast;
            std::uintptr_t storeType;
        };

        inline std::optional<Site> ResolveSite(const Layout& a_layout, std::uintptr_t a_anchor, const REL::Segment& a_text)
        {
            const auto matches = [&](std::uintptr_t a_address, std::span<const std::uint8_t> a_bytes) {
                return a_bytes.size() <= a_text.size() && a_address - a_text.address() <= a_text.size() - a_bytes.size() &&
                       REL::verify_code(a_address, a_bytes.data(), a_bytes.size());
            };
            const auto conversion = a_anchor + a_layout.conversionOffset;
            const auto storeType = a_anchor + a_layout.storeTypeOffset;
            if (a_anchor - a_text.address() >= a_text.size() ||
                !matches(conversion, a_layout.conversion) || !matches(storeType, a_layout.storeType))
                return std::nullopt;

            const auto   call = conversion + kCastOffset;
            std::int32_t displacement;
            std::memcpy(&displacement, a_layout.conversion.data() + kCastOffset + 1, sizeof(displacement));
            const auto cast = call + kCallSize + displacement;
            if (!matches(cast + kDereferenceOffset, kDereference))
                return std::nullopt;
            return Site{ call, cast, storeType };
        }

        struct Patch final : Xbyak::CodeGenerator
        {
            Patch(const Site& a_site, bool a_vr)
            {
                Xbyak::Label missing;
                test(rcx, rcx);
                jz(missing);
                mov(rax, a_site.cast);
                call(rax);
                test(rax, rax);
                jz(missing);
                jmp(ptr[rip]);
                dq(a_site.call + kCallSize);

                // The old value is already released. The scalar exit stores undefined without acquiring a reference.
                L(missing);
                static_assert(static_cast<std::uint32_t>(RE::GFxValue::ValueType::kUndefined) == 0);
                const auto& type = a_vr ? edi : ebx;
                xor_(type, type);
                jmp(ptr[rip]);
                dq(a_site.storeType);
            }
        };

        inline bool WritePatch(const Layout& a_layout, const Site& a_site, SKSE::Trampoline& a_trampoline)
        {
            Patch patch(a_site, a_layout.IsVR());
            patch.ready();
            if (a_trampoline.free_size() < patch.getSize())
                return false;

            const auto target = reinterpret_cast<std::intptr_t>(a_trampoline.allocate(patch));
            const auto distance = target - static_cast<std::intptr_t>(a_site.call + kCallSize);
            if (!std::in_range<std::int32_t>(distance))
                return false;

            std::array<std::uint8_t, kCallSize> jump{ 0xE9 };
            const auto                          displacement = static_cast<std::int32_t>(distance);
            std::memcpy(jump.data() + 1, &displacement, sizeof(displacement));
            return REL::safe_write(a_site.call, jump.data(), jump.size(), a_layout.conversion.data() + kCastOffset, kCallSize) &&
                   REL::verify_code(a_site.call, jump);
        }
    }

    inline void Install()
    {
        const auto& module = REL::Module::get();
        const auto* layout = detail::LayoutFor(module.version());
        if (!layout) {
            logger::warn("ScaleformDisplayObjectNullGuard: unsupported runtime {}, skipped"sv, module.version().string("."));
            return;
        }
        if (layout->IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("ScaleformDisplayObjectNullGuard: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const auto site = detail::ResolveSite(*layout, layout->anchor.address(), module.segment(REL::Segment::textx));
        if (!site) {
            logger::warn("ScaleformDisplayObjectNullGuard: unexpected display object conversion, skipped"sv);
            return;
        }
        if (!detail::WritePatch(*layout, *site, SKSE::GetTrampoline())) {
            logger::warn("ScaleformDisplayObjectNullGuard: could not install branch at {:X}"sv, site->call);
            return;
        }

        EF_INSTALLED("ScaleformDisplayObjectNullGuard"sv, "installed Scaleform display object null guard"sv);
    }
}
