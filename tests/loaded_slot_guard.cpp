#include "PCH.h"
#include "fixes/culling_freed_object_crash.h"
#include "fixes/scene_graph_detach_freed_crash.h"

#include <iostream>
#include <stdexcept>

namespace
{
    constexpr std::uint64_t kCalled = 77;
    constexpr std::uint64_t kSkipped = 99;

    using IntCall = std::uint64_t (*)(std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t);
    using FloatCall = double (*)(double, double, double, double);

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    // Returns kCalled only when the four integer arguments arrive intact.
    struct IntTarget final : Xbyak::CodeGenerator
    {
        IntTarget()
        {
            Xbyak::Label bad;
            cmp(rcx, 1);
            jne(bad);
            cmp(rdx, 2);
            jne(bad);
            cmp(r8, 3);
            jne(bad);
            cmp(r9, 4);
            jne(bad);
            mov(eax, kCalled);
            ret();
            L(bad);
            xor_(eax, eax);
            ret();
        }
    };

    struct FloatTarget final : Xbyak::CodeGenerator
    {
        FloatTarget()
        {
            addsd(xmm0, xmm1);
            addsd(xmm0, xmm2);
            addsd(xmm0, xmm3);
            ret();
        }
    };

    struct Resume final : Xbyak::CodeGenerator
    {
        explicit Resume(bool a_skipped)
        {
            if (a_skipped)
                mov(eax, kSkipped);
            add(rsp, 0x28);
            ret();
        }
    };

    // Reaches the cave the way a patched game function does: RSP 16-byte aligned, vtable in RAX.
    struct Entry final : Xbyak::CodeGenerator
    {
        Entry(const void* a_vtable, const void* a_cave)
        {
            sub(rsp, 0x28);
            mov(rax, reinterpret_cast<std::uintptr_t>(a_vtable));
            mov(r11, reinterpret_cast<std::uintptr_t>(a_cave));
            jmp(r11);
        }
    };

    template <class Function, class... Args>
    auto RunGuard(std::uintptr_t a_slot, Args... a_args)
    {
        const std::uintptr_t vtable[]{ a_slot };
        const auto           base = reinterpret_cast<std::uintptr_t>(vtable);
        const Resume         called(false);
        const Resume         skipped(true);

        const Fixes::CullingFreedObjectCrash::detail::Patch cave(base, base + sizeof(vtable), 0,
            reinterpret_cast<std::uintptr_t>(called.getCode()), reinterpret_cast<std::uintptr_t>(skipped.getCode()));
        const Entry                                         entry(vtable, cave.getCode());
        return entry.getCode<Function>()(a_args...);
    }

    void CheckEveryCallerGenerates()
    {
        using namespace Fixes::SceneGraphDetachFreedCrash::detail;
        constexpr std::uintptr_t kBase = 0x140000000;
        constexpr std::uintptr_t kEnd = 0x143000000;

        Fixes::CullingFreedObjectCrash::detail::Patch(kBase, kEnd, 0x1A8, kBase, kBase).ready();
        Fixes::CullingFreedObjectCrash::detail::ObjectLODPropertyPatch(kBase, kEnd, kBase, kBase).ready();
        LightAttachSubtreeAsNodePatch(kBase, kEnd, kBase, true).ready();
        LightAttachSubtreeAsNodePatch(kBase, kEnd, kBase, false).ready();
        LightAttachSubtreeFallbackPatch(kBase, kEnd, kBase).ready();
    }

    void CheckLowSlot()
    {
        const IntTarget   intTarget;
        const FloatTarget floatTarget;
        const auto        intSlot = reinterpret_cast<std::uintptr_t>(intTarget.getCode());
        const auto        floatSlot = reinterpret_cast<std::uintptr_t>(floatTarget.getCode());
        Check(intSlot < 0x7FF000000000 && floatSlot < 0x7FF000000000, "Targets must sit below the high DLL range");

        Check(RunGuard<IntCall>(intSlot, 1, 2, 3, 4) == kSkipped, "Low slot accepted with no module list");

        std::vector<util::ImageRange> images{
            { intSlot, intSlot + intTarget.getSize() },
            { floatSlot, floatSlot + floatTarget.getSize() }
        };
        std::ranges::sort(images, {}, &util::ImageRange::base);
        util::g_loadedImages.store(&images);

        Check(RunGuard<IntCall>(intSlot, 1, 2, 3, 4) == kCalled, "Low module slot rejected or integer arguments lost");
        Check(RunGuard<FloatCall>(floatSlot, 1.0, 2.0, 4.0, 8.0) == 15.0, "Low module slot rejected or float arguments lost");
        Check(RunGuard<IntCall>(intSlot + intTarget.getSize(), 1, 2, 3, 4) == kSkipped, "Slot at a module's end accepted");
        Check(RunGuard<IntCall>(0, 1, 2, 3, 4) == kSkipped, "Null slot accepted");
        Check(RunGuard<IntCall>(0x10, 1, 2, 3, 4) == kSkipped, "Garbage slot accepted");
        Check(RunGuard<IntCall>(0x800000000000, 1, 2, 3, 4) == kSkipped, "Non-canonical slot accepted");
        util::g_loadedImages.store(nullptr);
    }

    void CheckRefresh()
    {
        util::RefreshLoadedImages();
        const auto base = reinterpret_cast<std::uintptr_t>(::GetModuleHandleW(nullptr));
        Check(util::IsInLoadedImage(base), "Own module missing from the module list");
        Check(!util::IsInLoadedImage(0x10), "Unmapped address accepted");
    }
}

int main()
{
    try {
        CheckEveryCallerGenerates();
        CheckLowSlot();
        CheckRefresh();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
