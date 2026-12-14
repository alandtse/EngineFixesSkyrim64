#include "foot_ik_cache_lifetime.h"
#include <Windows.h>
#include <cstring>
#include <intrin.h>
#include <limits>

namespace Fixes::FootIkCacheLifetime::detail
{
    namespace
    {
        Resize originalResize{};
        Report installedReport{};
        bool   InitializeThunk(Array* array, std::uint32_t size)
        {
            return Initialize(array, size, originalResize, installedReport);
        }

        bool Relative(std::uint8_t* output, std::uintptr_t instruction, std::uintptr_t target)
        {
            const auto next = instruction + 5;
            if ((target >= next && target - next > INT32_MAX) ||
                (target < next && next - target > std::uint64_t{ INT32_MAX } + 1)) {
                return false;
            }
            const auto displacement = static_cast<std::int32_t>(target - next);
            std::memcpy(output + 1, &displacement, sizeof(displacement));
            return true;
        }

        [[noreturn]] void UnsafeRollback()
        {
            if (installedReport) {
                installedReport("code rollback could not be finalized safely; terminating");
            }
            OutputDebugStringA("Foot IK cache lifetime: code rollback could not be finalized safely\n");
            __fastfail(FAST_FAIL_FATAL_APP_EXIT);
        }

        bool Read(const void* address, void* destination, std::size_t size)
        {
            SIZE_T read{};
            return ReadProcessMemory(GetCurrentProcess(), address, destination, size, &read) && read == size;
        }

        bool MatchesBody(const std::uint8_t* address, std::size_t size, std::uint64_t expected)
        {
            std::array<std::uint8_t, 0x22D> actual{};
            if (size > actual.size() || !Read(address, actual.data(), size)) {
                return false;
            }
            std::uint64_t hash = 14695981039346656037ULL;
            for (const auto byte : std::span(actual).first(size)) {
                hash = (hash ^ byte) * 1099511628211ULL;
            }
            return hash == expected;
        }

        bool WritableTrampoline(std::uintptr_t begin)
        {
            const auto end = begin + trampolineBytes;
            while (begin < end) {
                MEMORY_BASIC_INFORMATION region{};
                if (VirtualQuery(reinterpret_cast<void*>(begin), &region, sizeof(region)) != sizeof(region) ||
                    region.State != MEM_COMMIT ||
                    (region.Protect != PAGE_EXECUTE_READWRITE && region.Protect != PAGE_EXECUTE_WRITECOPY)) {
                    return false;
                }
                begin = reinterpret_cast<std::uintptr_t>(region.BaseAddress) + region.RegionSize;
            }
            return true;
        }

        // These sites are within one page; acquiring its protection precedes either write.
        class WritablePage
        {
        public:
            WritablePage(void* address, const MemoryOperations& memory) :
                address_(address), memory_(memory)
            {
                valid_ = memory_.protect(address_, patchPageBytes, PAGE_EXECUTE_READWRITE, &previous_) != 0;
            }
            ~WritablePage()
            {
                if (!Restore()) {
                    UnsafeRollback();
                }
            }
            WritablePage(const WritablePage&) = delete;
            WritablePage& operator=(const WritablePage&) = delete;
            bool          Restore()
            {
                if (!valid_) {
                    return true;
                }
                DWORD discarded{};
                if (!memory_.protect(address_, patchPageBytes, previous_, &discarded)) {
                    return false;
                }
                valid_ = false;
                return true;
            }
            explicit operator bool() const { return valid_; }

        private:
            void*                   address_;
            const MemoryOperations& memory_;
            DWORD                   previous_{};
            bool                    valid_{};
        };
    }

    bool Initialize(Array* array, std::uint32_t size, Resize resize, Report report)
    {
        // Failure to reserve still leaves a bounded cache; the growth guard uses actual capacity.
        const bool reserved = resize(array, reserveCount);
        if (!reserved && report) {
            report("reserve failed; retaining a bounded cache");
        }
        return resize(array, size);
    }

    bool BuildTrampoline(std::uintptr_t base, std::uintptr_t cave, std::uintptr_t thunk,
        std::span<std::uint8_t> code, const Sites& sites)
    {
        if (sites != vrSites || code.size() < trampolineBytes) {
            return false;
        }
        std::memset(code.data(), 0, trampolineBytes);
        // Tail jump preserves the constructor's original call frame.
        code[0] = 0xFF;
        code[1] = 0x25;
        std::memcpy(code.data() + 6, &thunk, sizeof(thunk));

        constexpr std::uint8_t guard[] = {
            0x45, 0x8B, 0xF2,        // mov r14d,r10d
            0x49, 0x8D, 0x77, 0x40,  // lea rsi,[r15+40h]
            0x44, 0x89, 0xD0,        // mov eax,r10d
            0x83, 0xC0, 0x32,        // add eax,50
            0x72, 0x0A,              // jc fallback
            0x3B, 0x46, 0x08,        // cmp eax,[rsi+8]
            0x77, 0x05,              // ja fallback
            0xE9, 0, 0, 0, 0,        // jmp original argument setup and resize
            0x31, 0xDB,              // fallback: xor ebx,ebx
            0xE9, 0, 0, 0, 0         // jmp original unlock, returning null
        };
        std::memcpy(code.data() + 16, guard, sizeof(guard));
        return Relative(code.data() + 36, cave + 36, base + sites.lookup + growthSiteOffset + growthPatchBytes) &&
               Relative(code.data() + 43, cave + 43, base + sites.lookup + 0x1E0);
    }

    const char* Install(std::span<std::uint8_t> image, std::span<std::uint8_t> trampoline,
        const MemoryOperations& memory, Report report, const Sites& sites)
    {
        if (sites != vrSites) {
            return "unsupported VR address mappings";
        }
        const auto constructorPatch = sites.constructor + constructorCallOffset;
        const auto growthPatch = sites.lookup + growthSiteOffset;
        if (!image.data() || !trampoline.data() || image.size() < singletonAddress + sizeof(void*) ||
            trampoline.size() < trampolineBytes || !memory.protect || !memory.flush) {
            return "image or trampoline is too small";
        }
        const auto base = reinterpret_cast<std::uintptr_t>(image.data());
        const auto cave = reinterpret_cast<std::uintptr_t>(trampoline.data());
        if ((base & (patchPageBytes - 1)) || image.size() > (std::numeric_limits<std::uintptr_t>::max)() - base ||
            trampolineBytes > (std::numeric_limits<std::uintptr_t>::max)() - cave ||
            (cave < base + image.size() && base < cave + trampolineBytes)) {
            return "image or trampoline range is invalid or overlapping";
        }
        void* singleton{};
        void* constructingSingleton{};
        if (!Read(image.data() + singletonAddress, &singleton, sizeof(singleton)) ||
            !Read(image.data() + constructingSingletonAddress, &constructingSingleton, sizeof(constructingSingleton))) {
            return "foot-IK singleton storage is unreadable";
        }
        if (singleton || constructingSingleton) {
            return "foot-IK database already exists or is being constructed";
        }
        // Full native bodies protect array initialization, capacity, lock-release and null fallback.
        if (!MatchesBody(image.data() + sites.constructor, 0x126, 0x3FA9BEAE896C3196ULL) ||
            !MatchesBody(image.data() + sites.lookup, 0x22D, 0x6F3A9D2362347F56ULL) ||
            !MatchesBody(image.data() + sites.resize, 0xEB, 0x6E9A3BC7B600BBEEULL) ||
            !MatchesBody(image.data() + 0xA30FD6, 0x34, 0x04194FEC198F98BBULL)) {
            return "VR code signature mismatch or competing patch";
        }
        std::array<std::uint8_t, trampolineBytes>  code{};
        std::array<std::uint8_t, 5>                call{ 0xE8 };
        std::array<std::uint8_t, growthPatchBytes> branch{ 0xE9, 0, 0, 0, 0, 0x90, 0x90 };
        std::array<std::uint8_t, call.size()>      originalCall{};
        std::array<std::uint8_t, branch.size()>    originalBranch{};
        std::memcpy(originalCall.data(), image.data() + constructorPatch, originalCall.size());
        std::memcpy(originalBranch.data(), image.data() + growthPatch, originalBranch.size());
        if (!BuildTrampoline(base, cave, reinterpret_cast<std::uintptr_t>(&InitializeThunk), code, sites) ||
            !Relative(call.data(), base + constructorPatch, cave) ||
            !Relative(branch.data(), base + growthPatch, cave + 16)) {
            return "trampoline is outside rel32 reach";
        }
        if (!WritableTrampoline(cave)) {
            return "trampoline is not writable executable storage";
        }
        std::memcpy(trampoline.data(), code.data(), code.size());
        if (!memory.flush(GetCurrentProcess(), trampoline.data(), code.size())) {
            return "cannot flush trampoline instructions";
        }
        auto* const  patchPage = image.data() + (constructorPatch & ~(patchPageBytes - 1));
        WritablePage page(patchPage, memory);
        if (!page) {
            return "cannot make patch page writable";
        }
        const auto previousResize = originalResize;
        const auto previousReport = installedReport;
        installedReport = report;
        originalResize = reinterpret_cast<Resize>(base + sites.resize);
        // Guard first: the cache can never be left with reserve-only protection.
        std::memcpy(image.data() + growthPatch, branch.data(), branch.size());
        std::memcpy(image.data() + constructorPatch, call.data(), call.size());
        const bool flushed = memory.flush(GetCurrentProcess(), patchPage, patchPageBytes) != 0;
        if (flushed && page.Restore()) {
            return nullptr;
        }

        std::memcpy(image.data() + growthPatch, originalBranch.data(), originalBranch.size());
        std::memcpy(image.data() + constructorPatch, originalCall.data(), originalCall.size());
        originalResize = previousResize;
        const bool rollbackFlushed = memory.flush(GetCurrentProcess(), patchPage, patchPageBytes) != 0;
        const bool restored = page.Restore();
        if (!rollbackFlushed || !restored) {
            UnsafeRollback();
        }
        installedReport = previousReport;
        return flushed ? "cannot restore patch page protection; original bytes restored" :
                         "cannot flush patched instructions; original bytes restored";
    }
}
