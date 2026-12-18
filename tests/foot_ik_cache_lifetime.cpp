#include "../src/fixes/detail/foot_ik_cache_lifetime.h"
#include <iostream>
#include <limits>
#include <source_location>
#include <stdexcept>
#include <string>
#include <vector>
#include <xbyak/xbyak.h>

namespace detail = Fixes::FootIkCacheLifetime::detail;

namespace
{
    void Check(bool condition, const std::source_location& location = std::source_location::current())
    {
        if (!condition)
            throw std::runtime_error("foot IK check at line " + std::to_string(location.line()));
    }

    struct Storage
    {
        static constexpr std::size_t size = 0x600000;
        std::uint8_t*                data = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        Storage() { Check(data != nullptr); }
        ~Storage() { VirtualFree(data, 0, MEM_RELEASE); }
        Storage(const Storage&) = delete;
        Storage& operator=(const Storage&) = delete;
    };

    void CheckGuard()
    {
        Storage    memory;
        const auto base = reinterpret_cast<std::uintptr_t>(memory.data);
        auto*      cave = memory.data + 0x500000;
        Check(detail::BuildTrampoline(base, reinterpret_cast<std::uintptr_t>(cave), 0,
            { cave, detail::trampolineBytes }));
        Xbyak::CodeGenerator entry(128, memory.data);
        entry.push(entry.rbx);
        entry.push(entry.rsi);
        entry.push(entry.r14);
        entry.push(entry.r15);
        entry.mov(entry.ebx, 0x1234);
        entry.lea(entry.r15, entry.ptr[entry.rcx - 0x40]);
        entry.mov(entry.r10d, entry.edx);
        entry.jmp(cave + 16);
        const auto continuation = [&](std::size_t offset, bool allowed) {
            Xbyak::CodeGenerator code(128, memory.data + offset);
            Xbyak::Label         bad;
            code.mov(code.eax, 2);
            code.cmp(code.r14d, code.edx);
            code.jne(bad);
            code.cmp(code.rsi, code.rcx);
            code.jne(bad);
            code.cmp(code.ebx, allowed ? 0x1234 : 0);
            code.jne(bad);
            code.mov(code.eax, allowed ? 1 : 0);
            code.L(bad);
            code.pop(code.r15);
            code.pop(code.r14);
            code.pop(code.rsi);
            code.pop(code.rbx);
            code.ret();
        };
        continuation(detail::growthSite + 7, true);
        continuation(detail::vrSites.lookup + 0x1E0, false);
        Check(FlushInstructionCache(GetCurrentProcess(), memory.data, Storage::size) != 0);
        const auto guard = reinterpret_cast<int (*)(detail::Array*, std::uint32_t)>(memory.data);
        for (const auto capacity : { 0U, 1U, 49U, 50U, 51U, 999U, 1000U, UINT32_MAX }) {
            detail::Array array{ nullptr, capacity, 0, 50 };
            for (const auto count : { 0U, 1U, 49U, 50U, 950U, 951U, 1000U, UINT32_MAX - 50, UINT32_MAX - 49, UINT32_MAX }) {
                const bool allowed = std::uint64_t{ count } + 50 <= capacity;
                Check(guard(&array, count) == (allowed ? 1 : 0));
                Check(array.capacity == capacity && array.size == 50 && array.data == nullptr);
            }
        }
        std::array<std::uint8_t, detail::trampolineBytes> code{};
        Check(!detail::BuildTrampoline(base, base + (std::uint64_t{ 1 } << 33), 0, code));
        Check(!detail::BuildTrampoline(base, base, 0, std::span(code).first(8)));
        Check(!detail::BuildTrampoline(base, base, 0, code, {}));
    }

    std::vector<std::uint32_t> requests;
    bool                       failReserve{};
    bool                       failAll{};
    unsigned                   reports{};

    bool Resize(detail::Array* array, std::uint32_t count)
    {
        requests.push_back(count);
        if (failAll || (failReserve && count == detail::reserveCount))
            return false;
        if (array->capacity < count)
            array->capacity = count;
        array->size = count;
        return true;
    }

    void Report(const char*) noexcept { ++reports; }

    void CheckInitialization()
    {
        for (unsigned mode = 0; mode != 3; ++mode) {
            requests.clear();
            reports = 0;
            failReserve = mode == 1;
            failAll = mode == 2;
            detail::Array array{};
            Check(detail::Initialize(&array, 50, &Resize, &Report) == (mode != 2));
            Check(requests == std::vector<std::uint32_t>{ 1000, 50 });
            Check(array.capacity == (mode == 0 ? 1000U : mode == 1 ? 50U :
                                                                     0U));
            Check(array.size == (mode == 2 ? 0U : 50U));
            Check(reports == (mode == 0 ? 0U : 1U));
        }
    }

    void CheckMappings()
    {
        struct Mapping
        {
            std::uint64_t id, offset;
        };
        std::array<Mapping, 4> mappings{ { { 31988, 0x4F8730 }, { 42, 0x5678 }, { 32017, 0x4FA3E0 }, { 31978, 0x4F8010 } } };
        detail::Sites          sites{};
        Check(detail::ResolveSites(mappings, sites) && sites == detail::vrSites);
        for (const auto index : { 0, 2, 3 }) {
            const auto original = mappings[index];
            mappings[index].id = 0;
            Check(!detail::ResolveSites(mappings, sites));
            mappings[index] = original;
            for (const auto offset : { original.offset, std::uint64_t{ 0 }, original.offset + 1 }) {
                for (const bool first : { false, true }) {
                    std::vector<Mapping> duplicate(mappings.begin(), mappings.end());
                    duplicate.insert(first ? duplicate.begin() : duplicate.end(), { original.id, offset });
                    Check(!detail::ResolveSites(duplicate, sites));
                }
            }
            ++mappings[index].offset;
            Check(!detail::ResolveSites(mappings, sites));
            mappings[index] = original;
        }
        Check(!detail::ResolveSites(std::span<const Mapping>{}, sites));
        Check(detail::Install({}, {}) != nullptr);
    }
}

int main()
{
    try {
        CheckGuard();
        CheckInitialization();
        CheckMappings();
        std::cout << "PASS: emitted guard, reserve failures and missing/mismatched mappings\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
