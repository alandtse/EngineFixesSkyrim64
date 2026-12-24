#pragma once

#include "installed_fixes.h"

namespace Fixes::LightEffectOwnArt
{
    // A Light effect hangs its light on the "AttachLight" node of its art. The game looks for that node under the body part the art
    // is attached to, so another art on the same body, such as a readied spell in the hand, can be found first.
    namespace detail
    {
        struct AttachLightHitEffectVisitor
        {
            static RE::BSContainer::ForEachResult Visit(RE::AttachLightHitEffectVisitor* a_this, RE::ReferenceEffect* a_hitEffect)
            {
                if (a_hitEffect->GetAttached()) {
                    if (const RE::NiPointer<RE::NiAVObject> art{ a_hitEffect->Get3D() }) {
                        if (const auto node = art->GetObjectByName(RE::FixedStrings::GetSingleton()->attachLight)) {
                            a_this->attachLightNode = node;
                            return RE::BSContainer::ForEachResult::kStop;
                        }
                    }
                }
                return _Visit(a_this, a_hitEffect);
            }

            static inline REL::Relocation<decltype(Visit)> _Visit;
        };
    }

    inline void Install()
    {
        if (REL::Module::IsVR()) {
            logger::warn("LightEffectOwnArt: the visitor's slot is not verified on VR, skipped"sv);
            return;
        }

        constexpr std::size_t           kVisitSlot = 0x1;
        const auto                      visit = RELOCATION_ID(33610, 34388).address();
        REL::Relocation<std::uintptr_t> vtbl{ RE::AttachLightHitEffectVisitor::VTABLE[0] };
        if (reinterpret_cast<const std::uintptr_t*>(vtbl.address())[kVisitSlot] != visit) {
            logger::warn("LightEffectOwnArt: the visitor's slot holds an unexpected function, skipped"sv);
            return;
        }

        detail::AttachLightHitEffectVisitor::_Visit = visit;
        vtbl.write_vfunc(kVisitSlot, detail::AttachLightHitEffectVisitor::Visit);
        EF_INSTALLED("LightEffectOwnArt"sv, "installed light effect own art fix"sv);
    }
}
