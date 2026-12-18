#pragma once
#include <Windows.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace Fixes::FootIkCacheLifetime::detail
{
    inline constexpr std::uint32_t reserveCount = 1000;
    inline constexpr std::size_t   trampolineBytes = 64;
    inline constexpr std::size_t   resizeAddress = 0x4FA3E0;
    inline constexpr std::size_t   singletonAddress = 0x30A9F48;
    inline constexpr std::size_t   constructingSingletonAddress = 0x2FC4888;

    struct Sites
    {
        std::size_t constructor;
        std::size_t lookup;
        std::size_t resize;
        bool        operator==(const Sites&) const = default;
    };
    inline constexpr Sites       vrSites{ 0x4F8010, 0x4F8730, resizeAddress };
    inline constexpr std::size_t constructorCallOffset = 0x110;
    inline constexpr std::size_t growthSiteOffset = 0xF2;
    inline constexpr std::size_t growthPatchBytes = 7;
    inline constexpr std::size_t constructorCall = vrSites.constructor + constructorCallOffset;
    inline constexpr std::size_t growthSite = vrSites.lookup + growthSiteOffset;
    inline constexpr std::size_t patchPageBytes = 0x1000;
    static_assert(constructorCall / patchPageBytes == (growthSite + growthPatchBytes - 1) / patchPageBytes);

    /// Requires one exact mapping per site without invoking the fatal missing-ID lookup.
    template <class Mappings>
    bool ResolveSites(const Mappings& mappings, Sites& sites)
    {
        sites = {};
        for (const auto& mapping : mappings) {
            switch (mapping.id) {
            case 31978:
                if (sites.constructor || mapping.offset != vrSites.constructor)
                    return false;
                sites.constructor = mapping.offset;
                break;
            case 31988:
                if (sites.lookup || mapping.offset != vrSites.lookup)
                    return false;
                sites.lookup = mapping.offset;
                break;
            case 32017:
                if (sites.resize || mapping.offset != vrSites.resize)
                    return false;
                sites.resize = mapping.offset;
                break;
            }
        }
        return sites == vrSites;
    }

    // Verified VR 1.4.15 header: CommonLib's hkArray declaration has different size/capacity offsets.
    struct Array
    {
        void*         data;
        std::uint32_t capacity;
        std::uint32_t padding;
        std::uint32_t size;
    };
    static_assert(offsetof(Array, capacity) == 8);
    static_assert(offsetof(Array, size) == 0x10);
    using Resize = bool (*)(Array*, std::uint32_t);

    using Report = void (*)(const char*) noexcept;
    /// Reserves before publication, retaining the original logical size and allocator.
    bool Initialize(Array* array, std::uint32_t size, Resize resize, Report report = nullptr);

    /// Emits the same guard used by the plugin into caller-owned storage.
    bool BuildTrampoline(std::uintptr_t base, std::uintptr_t cave, std::uintptr_t thunk,
        std::span<std::uint8_t> code, const Sites& sites = vrSites);

    /// Startup-only OS operations, injectable for installation failure tests.
    struct MemoryOperations
    {
        decltype(&VirtualProtect)        protect = &VirtualProtect;
        decltype(&FlushInstructionCache) flush = &FlushInstructionCache;
    };

    /// Requires exclusive startup before database construction and persistent RWX trampoline storage.
    /// Returns a refusal reason, or null on success; unrecoverable rollback terminates the process.
    const char* Install(std::span<std::uint8_t> image, std::span<std::uint8_t> trampoline,
        const MemoryOperations& memory = {}, Report report = nullptr, const Sites& sites = vrSites);
}
