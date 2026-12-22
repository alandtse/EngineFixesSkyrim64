#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <optional>
#include <span>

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

    // Lowest address a plugin-DLL vfunc may live at. Starts at the Windows ASLR image range; LowerLoadedImageFloor()
    // drops it to the lowest loaded module once plugins are in, because Wine/Proton maps DLLs lower (~0x6FFF'xxxxxxxx)
    // and a hook there would otherwise be skipped. The generated guards read it at run time, so a later lowering applies.
    inline std::atomic<std::uintptr_t> g_loadedImageFloor{ 0x00007ff000000000ULL };
    static_assert(std::atomic<std::uintptr_t>::is_always_lock_free);

    inline void LowerLoadedImageFloor()
    {
        std::array<HMODULE, 2048> modules{};
        DWORD                     needed = 0;
        if (!::K32EnumProcessModules(::GetCurrentProcess(), modules.data(), static_cast<DWORD>(sizeof(modules)), &needed)) {
            logger::warn("loaded image floor: EnumProcessModules failed ({}), keeping {:#x}"sv, ::GetLastError(), g_loadedImageFloor.load());
            return;
        }
        const auto count = std::min<std::size_t>(needed / sizeof(HMODULE), modules.size());
        auto       floor = g_loadedImageFloor.load();
        for (std::size_t i = 0; i < count; ++i) {
            const auto base = reinterpret_cast<std::uintptr_t>(modules[i]);
            if (base != 0 && base < floor) {
                floor = base;
            }
        }
        if (floor != g_loadedImageFloor.load()) {
            g_loadedImageFloor.store(floor);
            logger::info("loaded image floor lowered to {:#x} ({} modules)"sv, floor, count);
        }
    }

    // Accepts a slot inside the main module, or inside the loaded-image range for plugin DLLs; result in r11.
    // The main module is checked explicitly because a preferred-base load (Wine/Proton, ASLR off) sits below that range.
    inline void EmitLoadedSlotGuard(Xbyak::CodeGenerator& a_gen, const Xbyak::Address& a_slotAddr,
        const Xbyak::Label& a_invalid, std::uintptr_t a_moduleBase, std::uintptr_t a_moduleEnd)
    {
        Xbyak::Label highRange, valid;

        a_gen.mov(Xbyak::util::r11, a_slotAddr);
        a_gen.test(Xbyak::util::r11, Xbyak::util::r11);
        a_gen.jz(a_invalid);
        a_gen.mov(Xbyak::util::r10, a_moduleBase);
        a_gen.cmp(Xbyak::util::r11, Xbyak::util::r10);
        a_gen.jb(highRange);
        a_gen.mov(Xbyak::util::r10, a_moduleEnd);
        a_gen.cmp(Xbyak::util::r11, Xbyak::util::r10);
        a_gen.jb(valid);
        a_gen.L(highRange);
        a_gen.mov(Xbyak::util::r10, reinterpret_cast<std::uintptr_t>(std::addressof(g_loadedImageFloor)));
        a_gen.mov(Xbyak::util::r10, a_gen.qword[Xbyak::util::r10]);
        a_gen.cmp(Xbyak::util::r11, Xbyak::util::r10);
        a_gen.jb(a_invalid);
        a_gen.mov(Xbyak::util::r10, 0x0000800000000000ULL);
        a_gen.cmp(Xbyak::util::r11, Xbyak::util::r10);
        a_gen.jae(a_invalid);
        a_gen.L(valid);
    }
}
