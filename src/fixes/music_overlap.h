#pragma once

#include "installed_fixes.h"

namespace Fixes::MusicOverlap
{
    namespace detail
    {
        inline void DoFinish(RE::BSIMusicType* a_self, bool a_immediate)
        {
            a_self->tracks[a_self->currentTrackIndex]->DoFinish(a_immediate, a_self->fadeTime < 4.0f ? 4.0f : a_self->fadeTime);
            a_self->typeStatus = static_cast<RE::BSIMusicType::MUSIC_STATUS>(a_self->tracks[a_self->currentTrackIndex]->GetMusicStatus());
        }
    }

    inline void Install()
    {
        // BGSMusicType's BSIMusicType vtable (slot 3 = DoFinish)
        REL::Relocation vtbl{ RE::BGSMusicType::VTABLE[1] };
        vtbl.write_vfunc(0x3, detail::DoFinish);

        EF_INSTALLED("MusicOverlap"sv, "installed music overlap fix"sv);
    }
}
