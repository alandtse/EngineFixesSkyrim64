// Executes the generated stub against a fake camera and stack frame.
#include "../src/fixes/detail/vr_shadow_cascade_frustum.h"

#undef NDEBUG
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <iostream>

using namespace Fixes::VRShadowCascadeFrustum::detail;

namespace
{
    struct Edges
    {
        float left;
        float right;
        float top;
        float bottom;
    };

    constexpr std::ptrdiff_t kCameraFrustumOffset = 0x1CC;
    constexpr std::size_t    kBufferSize = 0x200;

    Edges Reference(Edges a_edges)
    {
        const float right = (std::max)(a_edges.right, -a_edges.left);
        const float top = (std::max)(a_edges.top, -a_edges.bottom);
        return { -right, right, top, -top };
    }

    class Harness
    {
    public:
        Harness() :
            wrapper_(256), epilogue_(32)
        {
            epilogue_.pop(epilogue_.rbp);
            epilogue_.ret();
            epilogue_.ready();

            stub_ = std::make_unique<SymmetrizeStub>(reinterpret_cast<std::uintptr_t>(epilogue_.getCode()));
            stub_->ready();

            wrapper_.push(wrapper_.rbp);
            wrapper_.mov(wrapper_.rbp, wrapper_.rcx);
            wrapper_.movups(wrapper_.xmm0, wrapper_.ptr[wrapper_.rdx + kCameraFrustumOffset]);
            wrapper_.mov(wrapper_.rax, reinterpret_cast<std::uintptr_t>(stub_->getCode()));
            wrapper_.jmp(wrapper_.rax);
            wrapper_.ready();
        }

        Edges Run(Edges a_edges, bool a_ortho) const
        {
            alignas(16) std::array<std::byte, kBufferSize> camera{};
            alignas(16) std::array<std::byte, kBufferSize> frame{};
            std::memcpy(camera.data() + kCameraFrustumOffset, &a_edges, sizeof(a_edges));
            camera[kCameraOrthoOffset] = static_cast<std::byte>(a_ortho ? 1 : 0);

            using Entry = void (*)(void*, void*);
            reinterpret_cast<Entry>(const_cast<std::uint8_t*>(wrapper_.getCode()))(frame.data(), camera.data());

            Edges result{};
            std::memcpy(&result, frame.data() + kLocalFrustumOffset, sizeof(result));
            return result;
        }

    private:
        Xbyak::CodeGenerator            wrapper_;
        Xbyak::CodeGenerator            epilogue_;
        std::unique_ptr<SymmetrizeStub> stub_;
    };

    bool SameBits(const Edges& a_left, const Edges& a_right)
    {
        return std::memcmp(&a_left, &a_right, sizeof(Edges)) == 0;
    }
}

int main()
{
    const Harness harness;

    for (const Edges input : {
             Edges{ -1.4f, 1.2f, 0.9f, -1.3f },
             Edges{ -1.2f, 1.4f, 1.3f, -0.9f },
             Edges{ -1.0f, 1.0f, 0.75f, -0.75f },
             Edges{ -0.8f, 1.2f, 0.6f, -1.1f },
             Edges{ -2.5f, 0.1f, 0.05f, -2.5f } }) {
        assert(SameBits(harness.Run(input, false), Reference(input)));
    }

    const Edges ortho{ -1.4f, 1.2f, 0.9f, -1.3f };
    assert(SameBits(harness.Run(ortho, true), ortho));

    std::cout << "PASS: VR shadow cascade frustum stub\n";
}
