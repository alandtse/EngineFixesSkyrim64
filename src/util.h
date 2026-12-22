#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <iterator>
#include <memory>
#include <optional>
#include <span>
#include <vector>

#include <Psapi.h>

namespace util
{
    // Waiters spin rather than block: hold only across short, non-blocking sections.
    class SpinLock
    {
    public:
        void lock() noexcept
        {
            constexpr std::uint32_t kPauseSpins = 64;
            constexpr std::uint32_t kYieldSpins = 256;

            for (std::uint32_t spins = 0; flag_.exchange(true, std::memory_order_acquire); ++spins) {
                while (flag_.load(std::memory_order_relaxed)) {
                    if (spins < kPauseSpins) {
                        _mm_pause();
                    } else if (spins < kYieldSpins) {
                        ::SwitchToThread();
                    } else {
                        ::Sleep(1);
                    }
                    ++spins;
                }
            }
        }

        void unlock() noexcept { flag_.store(false, std::memory_order_release); }

    private:
        std::atomic_bool flag_{ false };
    };

    // True from 1.7.99 on; AE codegen shifted offsets/ids starting here.
    inline bool IsAE1799()
    {
        return REL::Module::IsAtLeast(SKSE::RUNTIME_SSE_1_7_99);
    }

    // Per-version value for a guard whose offsets/bytes shift across AE recompiles.
    template <class T>
    struct VersionedValue
    {
        REL::Version minVersion;
        T            value;
    };

    // a_table must be sorted ascending by minVersion; returns the highest entry <= running version.
    template <class T, std::size_t N>
    [[nodiscard]] const T& SelectForVersion(const std::array<VersionedValue<T>, N>& a_table)
    {
        static_assert(N >= 1, "must provide at least 1 versioned value");
        const auto version = REL::Module::get().version();
        const T*   best = std::addressof(a_table.front().value);
        for (const auto& entry : a_table) {
            if (version >= entry.minVersion) {
                best = std::addressof(entry.value);
            } else {
                break;
            }
        }
        return *best;
    }

    // Main-module [base, end); used to validate a dispatched vtable pointer is in-module.
    inline std::pair<std::uintptr_t, std::uintptr_t> GetModuleImageBounds()
    {
        const auto  base = REL::Module::get().base();
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        return { base, base + nt->OptionalHeader.SizeOfImage };
    }

    // Relocation-resilient fallback: finds a_pattern's one unique match in [a_base, a_end).
    inline std::optional<std::uintptr_t> FindUniqueSignature(
        std::span<const std::uint8_t> a_pattern, std::uintptr_t a_base, std::uintptr_t a_end)
    {
        if (a_pattern.empty() || a_end <= a_base || a_end - a_base < a_pattern.size()) {
            return std::nullopt;
        }

        const auto*                   begin = reinterpret_cast<const std::uint8_t*>(a_base);
        const auto*                   last = reinterpret_cast<const std::uint8_t*>(a_end) - a_pattern.size();
        std::optional<std::uintptr_t> found;
        for (const auto* p = begin; p <= last; ++p) {
            if (std::equal(a_pattern.begin(), a_pattern.end(), p)) {
                if (found) {
                    return std::nullopt;
                }
                found = reinterpret_cast<std::uintptr_t>(p);
            }
        }
        return found;
    }

    // Jumps to a_invalid unless a_reg is inside [a_base, a_end); clobbers r10.
    inline void EmitModuleRangeCheck(Xbyak::CodeGenerator& a_gen, const Xbyak::Reg64& a_reg,
        std::uintptr_t a_base, std::uintptr_t a_end, const Xbyak::Label& a_invalid)
    {
        a_gen.mov(Xbyak::util::r10, a_base);
        a_gen.cmp(a_reg, Xbyak::util::r10);
        a_gen.jb(a_invalid);
        a_gen.mov(Xbyak::util::r10, a_end);
        a_gen.cmp(a_reg, Xbyak::util::r10);
        a_gen.jae(a_invalid);
    }

    struct ImageRange
    {
        std::uintptr_t base;
        std::uintptr_t end;
    };

    // Sorted [base, end) of every loaded module, published by RefreshLoadedImages(). Snapshots are never freed:
    // a guard may still be searching an old one, and there are only a couple of refreshes per session.
    inline std::atomic<const std::vector<ImageRange>*> g_loadedImages{ nullptr };

    // Slow-path test used by the slot guard for a vfunc outside the main module and the high image range
    // (Wine/Proton maps plugin DLLs around 0x6FFF'xxxxxxxx). Before the first refresh it accepts nothing,
    // which is the previous behaviour.
    inline bool IsInLoadedImage(std::uintptr_t a_addr) noexcept
    {
        const auto* images = g_loadedImages.load(std::memory_order_acquire);
        if (!images || images->empty()) {
            return false;
        }
        const auto it = std::upper_bound(images->begin(), images->end(), a_addr,
            [](std::uintptr_t a_value, const ImageRange& a_range) { return a_value < a_range.base; });
        return it != images->begin() && a_addr < std::prev(it)->end;
    }

    inline void RefreshLoadedImages()
    {
        const auto           process = ::GetCurrentProcess();
        std::vector<HMODULE> modules(512);
        for (;;) {
            DWORD      needed = 0;
            const auto bytes = static_cast<DWORD>(modules.size() * sizeof(HMODULE));
            if (!::K32EnumProcessModules(process, modules.data(), bytes, &needed)) {
                logger::warn("loaded images: EnumProcessModules failed ({}), keeping previous list"sv, ::GetLastError());
                return;
            }
            if (needed <= bytes) {
                modules.resize(needed / sizeof(HMODULE));
                break;
            }
            modules.resize(needed / sizeof(HMODULE) + 64);  // modules loaded meanwhile; retry with room to spare
        }

        auto images = std::make_unique<std::vector<ImageRange>>();
        images->reserve(modules.size());
        for (const auto module : modules) {
            MODULEINFO info{};
            if (module && ::K32GetModuleInformation(process, module, &info, sizeof(info)) && info.SizeOfImage) {
                const auto base = reinterpret_cast<std::uintptr_t>(info.lpBaseOfDll);
                images->push_back({ base, base + info.SizeOfImage });
            }
        }
        std::ranges::sort(*images, {}, &ImageRange::base);
        logger::info("loaded images: {} module ranges for slot guards"sv, images->size());
        g_loadedImages.store(images.release(), std::memory_order_release);
    }

    // Accepts a slot inside the main module, inside the high image range used for DLLs on Windows, or (slow path)
    // inside any loaded module; result in r11. The main module is checked explicitly because a preferred-base load
    // (Wine/Proton, ASLR off) sits below the high range, and Wine/Proton also maps plugin DLLs below it.
    // Every caller jumps here from a game function body in place of a `call`, so RSP is 16-byte aligned and only
    // the call's argument registers (plus RAX and R11) need preserving around the helper call.
    inline void EmitLoadedSlotGuard(Xbyak::CodeGenerator& a_gen, const Xbyak::Address& a_slotAddr,
        const Xbyak::Label& a_invalid, std::uintptr_t a_moduleBase, std::uintptr_t a_moduleEnd)
    {
        using namespace Xbyak::util;
        Xbyak::Label highRange, slowPath, valid;

        a_gen.mov(r11, a_slotAddr);
        a_gen.test(r11, r11);
        a_gen.jz(a_invalid, Xbyak::CodeGenerator::T_NEAR);
        a_gen.mov(r10, a_moduleBase);
        a_gen.cmp(r11, r10);
        a_gen.jb(highRange);
        a_gen.mov(r10, a_moduleEnd);
        a_gen.cmp(r11, r10);
        a_gen.jb(valid, Xbyak::CodeGenerator::T_NEAR);
        a_gen.L(highRange);
        a_gen.mov(r10, 0x00007ff000000000ULL);
        a_gen.cmp(r11, r10);
        a_gen.jb(slowPath);
        a_gen.mov(r10, 0x0000800000000000ULL);
        a_gen.cmp(r11, r10);
        a_gen.jb(valid, Xbyak::CodeGenerator::T_NEAR);
        a_gen.jmp(a_invalid, Xbyak::CodeGenerator::T_NEAR);

        a_gen.L(slowPath);
        a_gen.push(rax);
        a_gen.push(rcx);
        a_gen.push(rdx);
        a_gen.push(r8);
        a_gen.push(r9);
        a_gen.push(r11);
        a_gen.sub(rsp, 0x60);  // 0x20 shadow space + xmm0-3; keeps RSP 16-byte aligned after the six pushes
        a_gen.movdqu(a_gen.xword[rsp + 0x20], xmm0);
        a_gen.movdqu(a_gen.xword[rsp + 0x30], xmm1);
        a_gen.movdqu(a_gen.xword[rsp + 0x40], xmm2);
        a_gen.movdqu(a_gen.xword[rsp + 0x50], xmm3);
        a_gen.mov(rcx, r11);
        a_gen.mov(rax, reinterpret_cast<std::uintptr_t>(&IsInLoadedImage));
        a_gen.call(rax);
        a_gen.movzx(r10d, al);
        a_gen.movdqu(xmm0, a_gen.xword[rsp + 0x20]);
        a_gen.movdqu(xmm1, a_gen.xword[rsp + 0x30]);
        a_gen.movdqu(xmm2, a_gen.xword[rsp + 0x40]);
        a_gen.movdqu(xmm3, a_gen.xword[rsp + 0x50]);
        a_gen.add(rsp, 0x60);
        a_gen.pop(r11);
        a_gen.pop(r9);
        a_gen.pop(r8);
        a_gen.pop(rdx);
        a_gen.pop(rcx);
        a_gen.pop(rax);
        a_gen.test(r10d, r10d);
        a_gen.jz(a_invalid, Xbyak::CodeGenerator::T_NEAR);

        a_gen.L(valid);
    }
}
