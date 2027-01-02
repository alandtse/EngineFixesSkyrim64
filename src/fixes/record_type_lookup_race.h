#pragma once

#include "installed_fixes.h"

namespace Fixes::RecordTypeLookupRace
{
    namespace detail
    {
        inline constexpr std::size_t kCacheHitBranch = 0x8;
    }

    inline void Install()
    {
        // TESForm::GetFormTypeFromRecordType caches its last answer in two unguarded globals.
        const auto lookup = REL::Relocation<std::uintptr_t>{ RELOCATION_ID(14468, 14624) }.address();
        const auto expected = REL::make_pattern<"3B 0D ?? ?? ?? ?? 8B D1 75 07 8B 05 ?? ?? ?? ?? C3 33 C0 48 8D 0D ?? ?? ?? ?? 66 0F 1F 44 00 00 39 11 74 10 FF C0 48 83 C1 18 3D 8A 00 00 00 72 EF 33 C0 C3 89 05 ?? ?? ?? ?? 89 15 ?? ?? ?? ?? C3">();
        if (!REL::verify_code(lookup, expected)) {
            logger::warn("record type lookup race fix: unexpected code, skipping"sv);
            return;
        }

        REL::safe_write(lookup + detail::kCacheHitBranch, REL::JMP8);
        EF_INSTALLED("RecordTypeLookupRace"sv, "installed record type lookup race fix"sv);
    }
}
