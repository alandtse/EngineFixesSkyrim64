#pragma once

#include "installed_fixes.h"

#include <span>
#include <utility>

// Renderer::WindowSizeChanged releases the render targets before BSShaderRenderTargets::Create makes them again, but
// skips every UAV, all depth targets after the first empty slot and the reflection cubemap, so their textures leak.

namespace Fixes::RenderTargetResizeLeak
{
    namespace detail
    {
        using RenderTarget = RE::BSGraphics::RenderTargetData;
        using DepthTarget = RE::BSGraphics::DepthStencilData;
        using CubemapTarget = RE::BSGraphics::CubemapRenderTargetData;

        // call [rax+68h] (ResizeBuffers); mov ecx, windowID; call CreateSwapChainRenderTargetView; mov rax, [rip+...]
        inline constexpr std::uint8_t   kExpectedResize[] = { 0xFF, 0x50, 0x68, 0x41, 0x8B, 0xCD, 0xE8 };
        inline constexpr std::uint8_t   kExpectedResizeAE[] = { 0xFF, 0x50, 0x68, 0x8B, 0x8C, 0x24, 0xC8, 0x00, 0x00, 0x00, 0xE8 };
        inline constexpr std::uint8_t   kExpectedReturn[] = { 0x48, 0x8B, 0x05 };
        inline constexpr std::ptrdiff_t kCallOffset = 0x238;
        inline constexpr std::ptrdiff_t kCallOffsetAE = 0x2E9;
        inline constexpr auto           kMinVRAddressLibrary = "0.207.0";

        inline REL::Relocation<void (*)(std::uint32_t)> g_createSwapChainRenderTargetView;

        template <class T>
        void ReleaseAndClear(T*& a_resource)
        {
            if (auto* resource = std::exchange(a_resource, nullptr))
                resource->Release();
        }

        inline void ReleaseDepthTarget(DepthTarget* a_target)
        {
            ReleaseAndClear(a_target->depthSRV);
            ReleaseAndClear(a_target->stencilSRV);
            for (auto& view : a_target->views)
                ReleaseAndClear(view);
            for (auto& view : a_target->readOnlyViews)
                ReleaseAndClear(view);
            ReleaseAndClear(a_target->texture);
        }

        inline void ReleaseLeftovers(std::span<RenderTarget> a_renderTargets, std::span<DepthTarget> a_depthTargets,
            std::span<CubemapTarget> a_cubemaps, void (*a_releaseDepthTarget)(DepthTarget*))
        {
            // The framebuffer slot borrows the window's views.
            for (auto& target : a_renderTargets.subspan(RE::RENDER_TARGET::kFRAMEBUFFER + 1))
                ReleaseAndClear(target.UAV);

            for (auto& target : a_depthTargets)
                a_releaseDepthTarget(&target);

            for (auto& cubemap : a_cubemaps) {
                for (auto& view : cubemap.cubeSideRTV)
                    ReleaseAndClear(view);
                ReleaseAndClear(cubemap.SRV);
                ReleaseAndClear(cubemap.texture);
            }
        }

        // The arrays are contiguous, and their lengths differ between runtimes.
        template <class T>
        std::span<T> ArrayUpTo(T* a_first, const void* a_end)
        {
            const auto bytes = reinterpret_cast<std::uintptr_t>(a_end) - reinterpret_cast<std::uintptr_t>(a_first);
            return { a_first, bytes / sizeof(T) };
        }

        inline void CreateSwapChainRenderTargetView(std::uint32_t a_windowID)
        {
            auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
            auto* renderTargets = renderer->GetRuntimeData().renderTargets;
            auto* depthTargets = renderer->GetDepthStencilData().depthStencils;
            auto& cubemaps = renderer->GetRendererData().cubemapRenderTargets;

            // AE inlines the engine's function; other mods hook it to free what they attached to a depth target.
            auto* releaseDepthTarget = &ReleaseDepthTarget;
            if (!REL::Module::IsAE()) {
                static REL::Relocation<void (*)(DepthTarget*)> engineRelease{ REL::ID(75628) };
                releaseDepthTarget = engineRelease.get();
            }

            ReleaseLeftovers(ArrayUpTo(renderTargets, depthTargets), ArrayUpTo(depthTargets, cubemaps), cubemaps, releaseDepthTarget);
            g_createSwapChainRenderTargetView(a_windowID);
        }
    }

    inline void Install()
    {
        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("render target resize leak fix: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const bool                          isAE = REL::Module::IsAE();
        const std::span<const std::uint8_t> expected = isAE ? std::span<const std::uint8_t>(detail::kExpectedResizeAE) : detail::kExpectedResize;

        REL::Relocation<std::uintptr_t> call{ RELOCATION_ID(75453, 77238), isAE ? detail::kCallOffsetAE : detail::kCallOffset };
        const auto                      expectedStart = call.address() + 1 - expected.size();
        if (!REL::verify_code(expectedStart, expected.data(), expected.size()) ||
            !REL::verify_code(call.address() + 5, detail::kExpectedReturn)) {
            logger::warn("render target resize leak fix: unexpected bytes in Renderer::WindowSizeChanged, skipped"sv);
            return;
        }

        detail::g_createSwapChainRenderTargetView = call.write_call<5>(detail::CreateSwapChainRenderTargetView);

        EF_INSTALLED("RenderTargetResizeLeak"sv, "installed render target resize leak fix"sv);
    }
}
