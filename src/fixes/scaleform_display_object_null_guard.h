#pragma once

#include "installed_fixes.h"

#include <cstdint>
#include <cstring>
#include <optional>

namespace Fixes::ScaleformDisplayObjectNullGuard
{
    namespace detail
    {
        constexpr auto        kMinVRAddressLibrary = "0.276.0";
        constexpr std::size_t kConversionOffset = 0x71F;
        constexpr std::size_t kStoreTypeOffset = 0x5AD;
        constexpr std::size_t kCastOffset = 8;
        constexpr std::size_t kCallSize = 5;

        // Resolve the handle, pass the result in RCX, cast it, then mark the output as managed.
        constexpr std::uint8_t kConversion[] = {
            0xE8, 0x9C, 0xD5, 0x01, 0x00, 0x48, 0x8B, 0xC8,
            0xE8, 0xD4, 0x38, 0x02, 0x00, 0xC7, 0x43, 0x08, 0x48, 0x00, 0x00, 0x00
        };
        constexpr std::uint8_t kStoreType[] = { 0x89, 0x7B, 0x08, 0xE9, 0xAC, 0x01, 0x00, 0x00 };

        struct Site
        {
            std::uintptr_t call;
            std::uintptr_t cast;
            std::uintptr_t storeType;
        };

        inline std::optional<Site> ResolveSite(std::uintptr_t a_anchor, const REL::Segment& a_text)
        {
            constexpr auto end = kConversionOffset + sizeof(kConversion);
            static_assert(kStoreTypeOffset + sizeof(kStoreType) <= end);
            if (a_text.size() < end || a_anchor - a_text.address() > a_text.size() - end ||
                !REL::verify_code(a_anchor + kConversionOffset, kConversion) ||
                !REL::verify_code(a_anchor + kStoreTypeOffset, kStoreType))
                return std::nullopt;

            const auto   call = a_anchor + kConversionOffset + kCastOffset;
            std::int32_t displacement;
            std::memcpy(&displacement, kConversion + kCastOffset + 1, sizeof(displacement));
            const auto cast = call + kCallSize + displacement;
            if (cast - a_text.address() >= a_text.size())
                return std::nullopt;
            return Site{ call, cast, a_anchor + kStoreTypeOffset };
        }

        struct Patch final : Xbyak::CodeGenerator
        {
            explicit Patch(const Site& a_site)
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

                // The converter already released the old value. Its scalar exit stores EDI and skips AddRef.
                L(missing);
                static_assert(static_cast<std::uint32_t>(RE::GFxValue::ValueType::kUndefined) == 0);
                xor_(edi, edi);
                jmp(ptr[rip]);
                dq(a_site.storeType);
            }
        };
    }

    inline void Install()
    {
        if (!REL::Module::IsVR())
            return;

        if (REL::Module::get().version() != SKSE::RUNTIME_VR_1_4_15) {
            logger::warn("ScaleformDisplayObjectNullGuard: unsupported VR runtime, skipped"sv);
            return;
        }
        if (!REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("ScaleformDisplayObjectNullGuard: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const REL::Relocation<std::uintptr_t> anchor{ REL::ID(80178) };
        const auto                            site = detail::ResolveSite(anchor.address(), REL::Module::get().segment(REL::Segment::textx));
        if (!site) {
            logger::warn("ScaleformDisplayObjectNullGuard: unexpected display object conversion at {:X}, skipped"sv, anchor.address() + detail::kConversionOffset);
            return;
        }

        detail::Patch patch(*site);
        patch.ready();
        auto& trampoline = SKSE::GetTrampoline();
        trampoline.write_branch<detail::kCallSize>(site->call, trampoline.allocate(patch));
        EF_INSTALLED("ScaleformDisplayObjectNullGuard"sv, "installed Scaleform display object null guard (VR)"sv);
    }
}
