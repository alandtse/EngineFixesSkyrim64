#include "PCH.h"
#include "fixes/foot_ik_cache_lifetime.h"

#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

namespace detail = Fixes::FootIkCacheLifetime::detail;

namespace
{
    constexpr std::uint32_t kBadRegister = 0xDEADBEEF;
    constexpr std::uint32_t kResumed = 1;
    constexpr std::uint32_t kRefused = 0;
    constexpr std::uint32_t kCorrupt = 2;

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    struct Entry final : Xbyak::CodeGenerator
    {
        Entry(bool a_isAE, std::uintptr_t a_cave)
        {
            push(rbx);
            push(rsi);
            push(rdi);
            push(rbp);
            push(r14);
            push(r15);
            mov(ebx, kBadRegister);
            mov(r10d, edx);
            lea(a_isAE ? rdi : r15, ptr[rcx - detail::kArrayOffset]);
            mov(rax, a_cave);
            jmp(rax);
        }
    };

    struct Continuation final : Xbyak::CodeGenerator
    {
        Continuation(bool a_isAE, bool a_resumed)
        {
            Xbyak::Label bad, done;
            mov(eax, kCorrupt);
            if (a_resumed) {
                cmp(ebx, kBadRegister);
                jne(bad);
                cmp(a_isAE ? ebp : r14d, r10d);
                jne(bad);
                cmp(rsi, a_isAE ? rdi : r15);
                je(bad);
                mov(eax, kResumed);
            } else {
                test(ebx, ebx);
                jne(bad);
                mov(eax, kRefused);
            }
            L(bad);
            pop(r15);
            pop(r14);
            pop(rbp);
            pop(rdi);
            pop(rsi);
            pop(rbx);
            ret();
        }
    };

    constexpr std::size_t kCapacityByte = 0x8;
    constexpr std::size_t kSizeByte = 0x10;

    struct RawArray
    {
        RawArray(std::uint32_t a_capacity, std::uint32_t a_size)
        {
            Set(a_capacity, a_size);
        }

        void Set(std::uint32_t a_capacity, std::uint32_t a_size)
        {
            std::memcpy(bytes + kCapacityByte, &a_capacity, sizeof(a_capacity));
            std::memcpy(bytes + kSizeByte, &a_size, sizeof(a_size));
        }

        detail::CacheArray& Get() { return *reinterpret_cast<detail::CacheArray*>(bytes); }

        alignas(detail::CacheArray) std::byte bytes[sizeof(detail::CacheArray)]{};
    };

    void CheckLayout()
    {
        static_assert(sizeof(detail::CacheArray) == 0x18);
        static_assert(detail::kCapacityOffset == kCapacityByte);
        static_assert(detail::kArrayOffset == 0x40);

        RawArray array{ 0xAAA1, 0xBBB2 };
        Check(array.Get().capacity() == 0xAAA1 && array.Get().size() == 0xBBB2 && array.Get().data() == nullptr, "CommonLib array layout differs from the engine's");
    }

    void CheckGuard(bool a_isAE)
    {
        Continuation             resume(a_isAE, true);
        Continuation             unlock(a_isAE, false);
        detail::GrowthGuardPatch cave(a_isAE, reinterpret_cast<std::uintptr_t>(resume.getCode()), reinterpret_cast<std::uintptr_t>(unlock.getCode()));
        Entry                    entry(a_isAE, reinterpret_cast<std::uintptr_t>(cave.getCode()));
        const auto               guard = entry.getCode<std::uint32_t (*)(detail::CacheArray*, std::uint32_t)>();

        constexpr auto kMax = (std::numeric_limits<std::uint32_t>::max)();
        for (const std::uint32_t capacity : { 0U, 49U, 50U, 51U, 999U, 1000U, kMax }) {
            RawArray array{ capacity, 50 };
            for (const std::uint32_t size : { 0U, 1U, 49U, 50U, 949U, 950U, 951U, 1000U, kMax - 50, kMax - 49, kMax }) {
                const bool allowed = std::uint64_t{ size } + detail::kGrowthEntries <= capacity;
                Check(guard(&array.Get(), size) == (allowed ? kResumed : kRefused), "growth guard decision is wrong");
                Check(array.Get().capacity() == capacity && array.Get().size() == 50 && array.Get().data() == nullptr, "growth guard modified the array");
            }
        }
    }

    std::vector<std::uint32_t> requests;
    std::uint32_t              failingRequest{};

    bool Resize(detail::CacheArray* a_array, std::uint32_t a_count)
    {
        requests.push_back(a_count);
        if (a_count == failingRequest)
            return false;
        reinterpret_cast<RawArray*>(a_array)->Set((std::max)(a_array->capacity(), a_count), a_count);
        return true;
    }

    void CheckInitialization()
    {
        for (const std::uint32_t failing : { 0U, detail::kReservedEntries, detail::kInitialEntries }) {
            requests.clear();
            failingRequest = failing;
            RawArray   array{ 0, 0 };
            const bool result = detail::Initialize(&array.Get(), detail::kInitialEntries, &Resize);
            Check(requests == std::vector<std::uint32_t>{ detail::kReservedEntries, detail::kInitialEntries }, "initialization requests are wrong");
            Check(result == (failing != detail::kInitialEntries), "initialization result is wrong");
            Check(array.Get().capacity() == (failing == detail::kReservedEntries ? detail::kInitialEntries : detail::kReservedEntries), "reserved capacity is wrong");
        }
    }
}

int main()
{
    try {
        CheckLayout();
        CheckGuard(false);
        CheckGuard(true);
        CheckInitialization();
        std::cout << "PASS: growth guard on both register layouts and cache initialization\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
