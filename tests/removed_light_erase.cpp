#include "PCH.h"
#include "fixes/removed_light_surface_lists.h"

#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace detail = Fixes::RemovedLightSurfaceLists::detail;

namespace
{
    // The array as the engine lays it out, so that no allocator of the game is needed.
    struct RawLights
    {
        void**        data;
        std::uint32_t capacity;
        std::uint32_t pad0C;
        std::uint32_t size;
        std::uint32_t pad14;
    };
    static_assert(sizeof(RawLights) == sizeof(detail::Lights));

    enum class Throws
    {
        kNever,
        kBefore,
        kAfter,
        kMoved
    };

    Throws        throws = Throws::kNever;
    std::uint32_t engineErases = 0;

    void Take(RawLights& a_lights, std::uint32_t a_index, std::uint32_t a_count)
    {
        for (auto i = a_index; i + a_count < a_lights.size; ++i)
            a_lights.data[i] = a_lights.data[i + a_count];
        a_lights.size -= a_count;
    }

    void EngineErase(detail::Lights* a_lights, std::uint32_t a_index, std::uint32_t a_count)
    {
        ++engineErases;
        Take(*reinterpret_cast<RawLights*>(a_lights), a_index, a_count);
    }

    void ChainedHook(detail::Lights* a_lights, std::uint32_t a_index, std::uint32_t a_count)
    {
        auto& lights = *reinterpret_cast<RawLights*>(a_lights);
        if (throws == Throws::kMoved)
            std::swap(lights.data[a_index], lights.data[lights.size - 1]);
        if (throws == Throws::kNever || throws == Throws::kAfter)
            Take(lights, a_index, a_count);
        if (throws != Throws::kNever)
            throw std::runtime_error("chained hook");
    }

    void Check(Throws a_throws, std::uint32_t a_lights, std::uint32_t a_index, std::uint32_t a_engineErases, const std::string& a_name)
    {
        // a zeroed light has no geometry, so the fix only compares its address
        std::vector<std::array<std::byte, sizeof(RE::BSLight)>> lights(a_lights);
        std::vector<void*>                                      entries;
        for (auto& light : lights)
            entries.push_back(light.data());
        void* const erased = entries[a_index];
        RawLights   raw{ entries.data(), a_lights, 0, a_lights, 0 };

        throws = a_throws;
        engineErases = 0;
        detail::Erase<0>::thunk(reinterpret_cast<detail::Lights*>(&raw), a_index, 1);

        if (raw.size != a_lights - 1)
            throw std::runtime_error(a_name + ": not exactly one light was taken");
        if (std::find(entries.begin(), entries.begin() + raw.size, erased) != entries.begin() + raw.size)
            throw std::runtime_error(a_name + ": the light is still in the array");
        if (engineErases != a_engineErases)
            throw std::runtime_error(a_name + ": wrong number of erases by the engine");
    }
}

int main()
{
    try {
        detail::engineErase = reinterpret_cast<std::uintptr_t>(&EngineErase);
        detail::Erase<0>::func = reinterpret_cast<std::uintptr_t>(&ChainedHook);

        Check(Throws::kNever, 3, 1, 0, "no throw");
        Check(Throws::kBefore, 3, 1, 1, "throws before its erase");
        Check(Throws::kBefore, 3, 2, 1, "throws before its erase, last light");
        Check(Throws::kBefore, 1, 0, 1, "throws before its erase, only light");
        Check(Throws::kAfter, 3, 1, 0, "throws after its erase");
        Check(Throws::kMoved, 3, 0, 1, "throws after moving the light");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
