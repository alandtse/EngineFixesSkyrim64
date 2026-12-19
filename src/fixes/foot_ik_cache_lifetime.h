#pragma once

#include "installed_fixes.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace Fixes::FootIkCacheLifetime
{
    namespace detail
    {
        inline constexpr std::uint32_t  kInitialEntries = 50;
        inline constexpr std::uint32_t  kGrowthEntries = 50;
        inline constexpr std::uint32_t  kReservedEntries = 1000;
        inline constexpr std::uintptr_t kArrayOffset = offsetof(RE::BGSFootIkRaycastInterfaceDB, raycastData);
        inline constexpr std::uintptr_t kCapacityOffset = 0x8;
        inline constexpr std::size_t    kResizeCallSize = 5;
        inline constexpr std::size_t    kPreCallCheckSize = 8;
        inline constexpr std::size_t    kGrowthPatchSize = 7;
        inline constexpr std::size_t    kBranchSize = 5;
        inline constexpr std::size_t    kTrailingNopSize = kGrowthPatchSize - kBranchSize;
        inline constexpr std::size_t    kPostPatchCheckSize = 8;
        inline constexpr std::uint8_t   kCallOpcode = 0xE8;
        inline constexpr auto           kMinVRAddressLibrary = "0.318.0";

        struct DatabaseGlobals
        {
            REL::Version  version;
            std::uint64_t published;
            std::uint64_t constructed;
        };

        // Raw RVAs: these data globals have no address library ids.
        inline constexpr std::array kDatabaseGlobals{
            DatabaseGlobals{ REL::Version{ 1, 5, 97, 0 }, 0x2F51EB8, 0x2EFF998 },
            DatabaseGlobals{ REL::Version{ 1, 6, 1170, 0 }, 0x31B2818, 0x3137788 },
            DatabaseGlobals{ REL::Version{ 1, 7, 104, 0 }, 0x325BB88, 0x31DF418 },
            DatabaseGlobals{ REL::Version{ 1, 4, 15, 0 }, 0x30A9F48, 0x2FC4888 },
        };

        inline constexpr std::uintptr_t kCreatorIdSE = 31978;
        inline constexpr std::uintptr_t kCreatorIdAE = 32736;
        inline constexpr std::uintptr_t kLookupIdSE = 31988;
        inline constexpr std::uintptr_t kLookupIdAE = 32742;
        inline constexpr std::uintptr_t kResizeIdSE = 32017;
        inline constexpr std::uintptr_t kResizeIdAE = 32769;

        inline constexpr std::uintptr_t kInitialSizeCallOffsetSEVR = 0x110;
        inline constexpr std::uintptr_t kInitialSizeCallOffsetAE = 0x109;
        inline constexpr std::uintptr_t kGrowthPatchOffsetSEVR = 0xF2;
        inline constexpr std::uintptr_t kGrowthPatchOffsetAE = 0x184;
        inline constexpr std::uintptr_t kUnlockOffsetSEVR = 0x1E0;
        inline constexpr std::uintptr_t kUnlockOffsetAE = 0x20B;

        inline constexpr std::uint8_t kExpectedPreCall[kPreCallCheckSize] = {
            0xBA, 0x32, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xCB
        };
        inline constexpr std::uint8_t kExpectedGrowthPatchSEVR[kGrowthPatchSize] = {
            0x45, 0x8B, 0xF2, 0x49, 0x8D, 0x77, 0x40
        };
        inline constexpr std::uint8_t kExpectedGrowthPatchAE[kGrowthPatchSize] = {
            0x41, 0x8B, 0xEA, 0x48, 0x8D, 0x77, 0x40
        };
        inline constexpr std::uint8_t kExpectedPostPatch[kPostPatchCheckSize] = {
            0x41, 0x8D, 0x52, 0x32, 0x48, 0x8B, 0xCE, 0xE8
        };
        inline constexpr std::uint8_t kExpectedUnlock[] = { 0x0F, 0xAE, 0xE8 };

        using CacheArray = RE::BSTArray<RE::BGSFootIkRaycastInterfaceDB::CachedRaycastData>;
        using Resize_t = bool (*)(CacheArray*, std::uint32_t);

        inline bool Initialize(CacheArray* a_array, std::uint32_t a_size, Resize_t a_resize)
        {
            if (!a_resize(a_array, kReservedEntries)) {
                logger::warn("foot IK cache lifetime fix: reserving {} cache entries failed; lookups will return null past the initial capacity"sv, kReservedEntries);
            }
            return a_resize(a_array, a_size);
        }

        inline bool InitializeCache(CacheArray* a_array, std::uint32_t a_size)
        {
            const auto resize = reinterpret_cast<Resize_t>(REL::Relocation<std::uintptr_t>{ RELOCATION_ID(kResizeIdSE, kResizeIdAE) }.address());
            return Initialize(a_array, a_size, resize);
        }

        struct GrowthGuardPatch final : Xbyak::CodeGenerator
        {
            GrowthGuardPatch(bool a_isAE, std::uintptr_t a_resume, std::uintptr_t a_unlock)
            {
                if (a_isAE) {
                    mov(ebp, r10d);
                    lea(rsi, ptr[rdi + kArrayOffset]);
                } else {
                    mov(r14d, r10d);
                    lea(rsi, ptr[r15 + kArrayOffset]);
                }
                mov(eax, r10d);
                add(eax, kGrowthEntries);
                jc("fallback");
                cmp(eax, dword[rsi + kCapacityOffset]);
                ja("fallback");
                jmp(ptr[rip]);
                dq(a_resume);
                L("fallback");
                xor_(ebx, ebx);
                jmp(ptr[rip]);
                dq(a_unlock);
            }
        };
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("foot IK cache lifetime fix: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const bool isAE = REL::Module::IsAE();

        const auto globals = std::ranges::find(detail::kDatabaseGlobals, REL::Module::get().version(), &detail::DatabaseGlobals::version);
        if (globals == detail::kDatabaseGlobals.end()) {
            logger::warn("foot IK cache lifetime fix: database globals are not verified on {}, skipping"sv, REL::Module::get().version().string("."));
            return;
        }
        if (*REL::Relocation<void**>{ REL::Offset{ globals->published } } || *REL::Relocation<void**>{ REL::Offset{ globals->constructed } }) {
            logger::warn("foot IK cache lifetime fix: the database already exists, skipping"sv);
            return;
        }

        REL::Relocation<std::uintptr_t> initialSizeCall{ RELOCATION_ID(detail::kCreatorIdSE, detail::kCreatorIdAE),
            isAE ? detail::kInitialSizeCallOffsetAE : detail::kInitialSizeCallOffsetSEVR };
        REL::Relocation<std::uintptr_t> lookup{ RELOCATION_ID(detail::kLookupIdSE, detail::kLookupIdAE) };
        REL::Relocation<std::uintptr_t> resize{ RELOCATION_ID(detail::kResizeIdSE, detail::kResizeIdAE) };

        const auto growthPatch = lookup.address() + (isAE ? detail::kGrowthPatchOffsetAE : detail::kGrowthPatchOffsetSEVR);
        const auto unlock = lookup.address() + (isAE ? detail::kUnlockOffsetAE : detail::kUnlockOffsetSEVR);

        const auto*  callBytes = reinterpret_cast<const std::uint8_t*>(initialSizeCall.address());
        std::int32_t rel32;
        std::memcpy(&rel32, callBytes + 1, sizeof(rel32));
        const auto callTarget = initialSizeCall.address() + detail::kResizeCallSize + rel32;
        if (!REL::verify_code(initialSizeCall.address() - detail::kPreCallCheckSize, detail::kExpectedPreCall) ||
            callBytes[0] != detail::kCallOpcode || callTarget != resize.address()) {
            logger::warn("foot IK cache lifetime fix: unexpected cache initialization call site {:X}, skipping"sv, initialSizeCall.address());
            return;
        }

        const auto* expectedGrowth = isAE ? detail::kExpectedGrowthPatchAE : detail::kExpectedGrowthPatchSEVR;
        if (!REL::verify_code(growthPatch, expectedGrowth, detail::kGrowthPatchSize) ||
            !REL::verify_code(growthPatch + detail::kGrowthPatchSize, detail::kExpectedPostPatch) ||
            !REL::verify_code(unlock, detail::kExpectedUnlock)) {
            logger::warn("foot IK cache lifetime fix: unexpected bytes at lookup growth patch {:X}, skipping"sv, growthPatch);
            return;
        }

        auto&                    trampoline = SKSE::GetTrampoline();
        detail::GrowthGuardPatch patch(isAE, growthPatch + detail::kGrowthPatchSize, unlock);
        patch.ready();

        initialSizeCall.write_call<detail::kResizeCallSize>(detail::InitializeCache);
        REL::Relocation<std::uintptr_t>{ growthPatch }.write_branch<detail::kBranchSize>(trampoline.allocate(patch));
        REL::Relocation<std::uintptr_t>{ growthPatch + detail::kBranchSize }.write_fill(REL::NOP, detail::kTrailingNopSize);

        EF_INSTALLED("FootIkCacheLifetime"sv, "installed foot IK cache lifetime fix (1000-entry capacity)"sv);
    }
}
