#include "PCH.h"

#include "fixes/render_target_resize_leak.h"

#include <array>
#include <iostream>
#include <memory>
#include <vector>

namespace detail = Fixes::RenderTargetResizeLeak::detail;

namespace
{
    // Only Release, the third IUnknown entry, may be called.
    struct Resource
    {
        void* const* vtable;
        int          references = 1;

        static std::uint32_t      Release(Resource* a_this) { return static_cast<std::uint32_t>(--a_this->references); }
        static inline void* const kVtable[] = { nullptr, nullptr, reinterpret_cast<void*>(&Release) };
    };

    std::vector<std::unique_ptr<Resource>> resources;

    template <class T>
    Resource* Attach(T*& a_slot)
    {
        auto* resource = resources.emplace_back(std::make_unique<Resource>(Resource::kVtable)).get();
        a_slot = reinterpret_cast<T*>(resource);
        return resource;
    }

    bool failed = false;

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition) {
            std::cerr << "FAILED: " << a_message << '\n';
            failed = true;
        }
    }
}

int main()
{
    std::array<detail::RenderTarget, 4>  renderTargets{};
    std::array<detail::DepthTarget, 4>   depthTargets{};
    std::array<detail::CubemapTarget, 1> cubemaps{};

    detail::ReleaseLeftovers(renderTargets, depthTargets, cubemaps, &detail::ReleaseDepthTarget);
    Check(resources.empty(), "empty slots at first start are left alone");

    auto* borrowed = Attach(renderTargets[RE::RENDER_TARGET::kFRAMEBUFFER].UAV);
    Attach(renderTargets[1].UAV);
    Attach(renderTargets[3].UAV);

    // Depth slot 1 stays empty: the engine stops there.
    for (auto index : { 0, 2, 3 }) {
        auto& target = depthTargets[index];
        Attach(target.texture);
        Attach(target.depthSRV);
        Attach(target.stencilSRV);
        for (auto& view : target.views)
            Attach(view);
        for (auto& view : target.readOnlyViews)
            Attach(view);
    }

    Attach(cubemaps[0].texture);
    Attach(cubemaps[0].SRV);
    for (auto& view : cubemaps[0].cubeSideRTV)
        Attach(view);

    detail::ReleaseLeftovers(renderTargets, depthTargets, cubemaps, &detail::ReleaseDepthTarget);
    detail::ReleaseLeftovers(renderTargets, depthTargets, cubemaps, &detail::ReleaseDepthTarget);

    Check(borrowed->references == 1 && renderTargets[0].UAV, "the framebuffer's borrowed view is kept");
    for (const auto& resource : resources)
        Check(resource.get() == borrowed || resource->references == 0, "each leftover is released exactly once");
    Check(!renderTargets[1].UAV && !depthTargets[3].texture && !depthTargets[3].views[7] && !cubemaps[0].texture && !cubemaps[0].cubeSideRTV[5],
        "released slots are cleared");

    Check(detail::ArrayUpTo(renderTargets.data(), renderTargets.data() + 3).size() == 3, "array length comes from the next array's address");

    return failed ? 1 : 0;
}
