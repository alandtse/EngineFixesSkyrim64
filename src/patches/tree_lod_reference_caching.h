#pragma once

#include "installed_fixes.h"

namespace Patches::TreeLodReferenceCaching
{
    namespace detail
    {
        inline std::uint16_t Float2Half(float a_value)
        {
            static REL::Relocation<std::uint16_t (*)(float)> func{ RELOCATION_ID(74491, 76217) };
            return func(a_value);
        }

        using HashMap = tbb::concurrent_hash_map<std::uint32_t, RE::TESObjectREFR*>;

        inline HashMap g_treeReferenceCache;

        void UpdateBlockVisibility(RE::BGSDistantTreeBlock* a_data);

        inline bool HasTreeLod(const RE::TESBoundObject* a_boundObject)
        {
            using STATFlags = RE::TESObjectSTAT::RecordFlags;
            return a_boundObject->GetFormFlags() & STATFlags::kHasTreeLOD || a_boundObject->Is(RE::FormType::Tree);
        }

        inline void RemoveCachedForm(const RE::FormID a_baseId)
        {
            g_treeReferenceCache.erase(a_baseId);
        }

        inline void ClearCache()
        {
            g_treeReferenceCache.clear();
        }

        inline void Install()
        {
            REL::Relocation updateBlockVisibility{ RELOCATION_ID(30839, 31660) };
            updateBlockVisibility.replace_func(VAR_NUM(0x241, 0x2C5, 0x299), UpdateBlockVisibility);
        }
    }

    inline void Install()
    {
        detail::Install();

        EF_INSTALLED("TreeLodReferenceCaching"sv, "installed tree lod reference caching patch"sv);
    }
}
