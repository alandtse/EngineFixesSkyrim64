#pragma once

#include "installed_fixes.h"

namespace Fixes::LipSync
{
    inline void Install()
    {
        const std::array offsets{
            VAR_NUM(0x1E, 0x27),
            VAR_NUM(0x3A, 0x67),
            VAR_NUM(0x9A, 0xF4),
            VAR_NUM(0xD8, 0x126),
        };

        REL::Relocation<std::uintptr_t> targetBase{ RELOCATION_ID(16023, 16267) };

        const std::array displacements{
            VAR_NUM(0x11, 0x0D),
            VAR_NUM(0x11, 0x09),
            VAR_NUM(0x11, 0x05),
            VAR_NUM(0x0F, 0x03),
        };

        constexpr auto JNS = std::uint8_t{ 0x79 };
        constexpr auto JS = std::uint8_t{ 0x78 };
        constexpr auto JMP = std::uint8_t{ 0xEB };
        constexpr auto NOP = std::uint8_t{ 0x90 };

        std::size_t patched = 0;
        for (std::size_t i = 0; i < offsets.size(); ++i) {
            const auto address = targetBase.address() + offsets[i];
            // AE's fourth branch is inverted: it skips the zeroing that the other three jump to.
            const bool inverted = REL::Module::IsAE() && i == offsets.size() - 1;

            const std::array<std::uint8_t, 2> expected{ inverted ? JS : JNS, static_cast<std::uint8_t>(displacements[i]) };
            if (!REL::verify_code(address, expected)) {
                logger::warn("lip sync fix: unexpected bytes at offset {:X}, skipping"sv, offsets[i]);
                continue;
            }

            REL::Relocation<std::uintptr_t> site{ address };
            if (inverted) {
                site.write_fill(NOP, 2);
            } else {
                site.write(JMP);
            }
            ++patched;
        }

        if (patched != offsets.size()) {
            return;
        }

        EF_INSTALLED("LipSync"sv, "installed lip sync fix"sv);
    }
}
