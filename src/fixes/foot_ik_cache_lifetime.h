#pragma once

#include "detail/foot_ik_cache_lifetime.h"
#include "installed_fixes.h"

#include <exception>

namespace Fixes::FootIkCacheLifetime
{
    inline void Report(const char* message) noexcept
    {
        try {
            logger::warn("foot IK cache lifetime: {}", message);
        } catch (...) {
            OutputDebugStringA(message);
        }
    }

    inline void Install()
    {
        if (!REL::Module::IsVR() || REL::Module::get().version() != SKSE::RUNTIME_VR_1_4_15)
            return;

        detail::Sites sites{};
        std::uint8_t* storage{};
        try {
            if (!detail::ResolveSites(REL::Offset2ID{}, sites)) {
                Report("skipped: VR Address Library lacks the verified Foot IK mappings; update the library");
                return;
            }
            auto& trampoline = SKSE::GetTrampoline();
            if (trampoline.free_size() < detail::trampolineBytes) {
                Report("skipped: insufficient trampoline storage");
                return;
            }
            storage = static_cast<std::uint8_t*>(trampoline.allocate(detail::trampolineBytes));
        } catch (const std::exception& error) {
            Report("skipped: cannot prepare Foot IK patch storage or address mappings");
            Report(error.what());
            return;
        }
        const auto [base, end] = util::GetModuleImageBounds();
        if (const auto error = detail::Install({ reinterpret_cast<std::uint8_t*>(base), end - base },
                { storage, detail::trampolineBytes }, {}, &Report, sites)) {
            Report(error);
            return;
        }
        EF_INSTALLED("FootIkCacheLifetime"sv, "installed VR foot IK cache lifetime fix (1000-entry capacity)"sv);
    }
}
