#include "../src/fixes/detail/foot_ik_cache_lifetime.h"
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <latch>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace footik = Fixes::FootIkCacheLifetime::detail;

namespace
{
    void Require(bool condition, const char* message)
    {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    struct Database
    {
        std::uint8_t  prefix[0x40]{};
        footik::Array array{};
    };
    static_assert(offsetof(Database, array) == 0x40);
    struct Bucket
    {
        std::uintptr_t character;
        std::uint32_t  handle;
        std::uint32_t  slot;
        void*          next;
    };
    static_assert(sizeof(Bucket) == 0x18);

    struct Allocation
    {
        void*       data;
        std::size_t size;
        bool        freed;
    };
    std::vector<Allocation> allocations;
    bool                    failReserve{};
    bool                    failEntries{};
    std::uint32_t           frees{};

    void* Allocate(void*, std::size_t bytes, std::uint32_t, bool)
    {
        if ((failReserve && bytes == footik::reserveCount * 0x38) ||
            (failEntries && bytes != 64 * sizeof(Bucket))) {
            return nullptr;
        }
        const auto rounded = (bytes + 0xFFF) & ~std::size_t{ 0xFFF };
        void*      data = VirtualAlloc(nullptr, rounded, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        Require(data != nullptr, "test allocator failed");
        allocations.push_back({ data, rounded, false });
        return data;
    }

    void Free(void*, void* data, bool)
    {
        if (!data) {
            return;
        }
        const auto it = std::find_if(allocations.begin(), allocations.end(),
            [data](const auto& allocation) { return allocation.data == data && !allocation.freed; });
        Require(it != allocations.end(), "unexpected or repeated free");
        DWORD previous{};
        Require(VirtualProtect(data, it->size, PAGE_NOACCESS, &previous) != 0, "cannot guard retired allocation");
        it->freed = true;
        ++frees;
    }

    void Copy(void* destination, std::size_t capacity, const void* source, std::size_t size)
    {
        Require(size <= capacity, "copy exceeds allocation");
        std::memcpy(destination, source, size);
    }

    void Lock(std::uint32_t* words, std::uint32_t)
    {
        std::atomic_ref owner(words[0]);
        std::atomic_ref count(words[1]);
        const auto      tid = GetCurrentThreadId();
        if (owner.load(std::memory_order_acquire) == tid) {
            count.fetch_add(1);
            return;
        }
        std::uint32_t expected{};
        while (!count.compare_exchange_weak(expected, 1, std::memory_order_acquire)) {
            expected = 0;
            std::this_thread::yield();
        }
        owner.store(tid, std::memory_order_release);
    }

    void Hash(std::uint32_t* result, std::uintptr_t) { *result = 0; }
    bool UpdateMap(void*, Bucket* buckets, std::uint32_t, const std::uintptr_t* character,
        const std::uint32_t* value, void*)
    {
        Require(buckets->character == *character, "wrong test map character");
        buckets->handle = value[0];
        buckets->slot = value[1];
        return true;
    }

    void ResolveActor(std::uint8_t* entry, const std::uint32_t* handle)
    {
        std::memcpy(entry + 8, handle, sizeof(*handle));
        entry[0x2D] = 0;
    }
    std::uint32_t Raycast(void*) { return 0xC0FFEE; }

    // SEH is confined to the intentionally invalid access in the baseline fixture.
    DWORD Probe(void* entry)
    {
        __try {
            auto*      table = *static_cast<std::uintptr_t**>(entry);
            const auto raycast = reinterpret_cast<std::uint32_t (*)(void*)>(table[1]);
            return raycast(entry) == 0xC0FFEE ? 0 : ERROR_INVALID_DATA;
        } __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ?
                        EXCEPTION_EXECUTE_HANDLER :
                        EXCEPTION_CONTINUE_SEARCH) {
            return EXCEPTION_ACCESS_VIOLATION;
        }
    }

    void AbsoluteJump(std::uint8_t* at, std::uintptr_t destination)
    {
        const std::uint8_t op[]{ 0xFF, 0x25, 0, 0, 0, 0 };
        std::memcpy(at, op, sizeof(op));
        std::memcpy(at + 6, &destination, sizeof(destination));
    }

    class Fixture
    {
    public:
        explicit Fixture(const std::filesystem::path& snapshot)
        {
            std::ifstream input(snapshot, std::ios::binary | std::ios::ate);
            Require(input.good(), "cannot open snapshot");
            const auto length = input.tellg();
            Require(length > 0 && length < 128 * 1024 * 1024, "snapshot size outside test bounds");
            std::vector<std::uint8_t> file(static_cast<std::size_t>(length));
            input.seekg(0);
            input.read(reinterpret_cast<char*>(file.data()), length);
            Require(input.good(), "snapshot read failed");
            Require(file.size() >= sizeof(IMAGE_DOS_HEADER), "missing DOS header");
            const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(file.data());
            Require(dos->e_magic == IMAGE_DOS_SIGNATURE && dos->e_lfanew >= 0 &&
                        static_cast<std::size_t>(dos->e_lfanew) + sizeof(IMAGE_NT_HEADERS64) <= file.size(),
                "bad PE header");
            const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(file.data() + dos->e_lfanew);
            Require(nt->Signature == IMAGE_NT_SIGNATURE && nt->FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64 &&
                        nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC,
                "not an x64 PE");
            const auto sectionOffset = static_cast<std::size_t>(dos->e_lfanew) + sizeof(DWORD) +
                                       sizeof(IMAGE_FILE_HEADER) + nt->FileHeader.SizeOfOptionalHeader;
            Require(nt->FileHeader.SizeOfOptionalHeader >= sizeof(IMAGE_OPTIONAL_HEADER64) &&
                        sectionOffset <= file.size() && nt->FileHeader.NumberOfSections != 0 &&
                        nt->FileHeader.NumberOfSections <= (file.size() - sectionOffset) / sizeof(IMAGE_SECTION_HEADER),
                "section table outside file");
            size_ = nt->OptionalHeader.SizeOfImage;
            Require(size_ > footik::singletonAddress + 8 && size_ < 128 * 1024 * 1024, "image size outside test bounds");
            const auto* sections = reinterpret_cast<const IMAGE_SECTION_HEADER*>(file.data() + sectionOffset);
            for (std::uint16_t i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
                const auto& section = sections[i];
                Require(static_cast<std::size_t>(section.PointerToRawData) + section.SizeOfRawData <= file.size() &&
                            static_cast<std::size_t>(section.VirtualAddress) + section.SizeOfRawData <= size_,
                    "section outside bounds");
            }
            image_ = static_cast<std::uint8_t*>(VirtualAlloc(nullptr, size_ + 0x1000,
                MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
            Require(image_ != nullptr, "cannot allocate isolated image");
            for (std::uint16_t i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
                const auto& section = sections[i];
                std::memcpy(image_ + section.VirtualAddress, file.data() + section.PointerToRawData, section.SizeOfRawData);
            }
            // Host services are replaced; lookup, resize, allocation policy and entry lifecycle stay native.
            Hook(0xC3D0E0, &Allocate);
            Hook(0xC3D3E0, &Free);
            Hook(0x109E10, &Copy);
            Hook(0x143380, &Lock);
            Hook(0xC413F0, &Hash);
            Hook(0x4F9750, &UpdateMap);
            Hook(0x4F8D10, &ResolveActor);
            *reinterpret_cast<std::uint32_t*>(image_ + 0x1F81D88) = 2;
            *reinterpret_cast<std::uint64_t*>(image_ + 0x2FEA048) = 0;
            *reinterpret_cast<void**>(image_ + footik::singletonAddress) = nullptr;
            *reinterpret_cast<void**>(image_ + footik::constructingSingletonAddress) = nullptr;
            *reinterpret_cast<std::uintptr_t*>(image_ + 0x157F3E8) = reinterpret_cast<std::uintptr_t>(&GetCurrentThreadId);
            *reinterpret_cast<std::uintptr_t*>(image_ + 0x16A2888) = reinterpret_cast<std::uintptr_t>(image_ + 0x4F9EE0);
            *reinterpret_cast<std::uintptr_t*>(image_ + 0x16A2890) = reinterpret_cast<std::uintptr_t>(&Raycast);
            Require(FlushInstructionCache(GetCurrentProcess(), image_, size_) != 0, "fixture instruction flush failed");
        }
        ~Fixture()
        {
            for (const auto& allocation : allocations) {
                VirtualFree(allocation.data, 0, MEM_RELEASE);
            }
            allocations.clear();
            VirtualFree(image_, 0, MEM_RELEASE);
        }
        Fixture(const Fixture&) = delete;
        Fixture& operator=(const Fixture&) = delete;
        template <class T>
        void Hook(std::size_t rva, T function)
        {
            AbsoluteJump(image_ + rva, reinterpret_cast<std::uintptr_t>(function));
        }
        const char* Install(const footik::MemoryOperations& memory = {})
        {
            return footik::Install(ImageSpan(), Trampoline(), memory);
        }
        void Construct(std::uint32_t expectedSize = 50)
        {
            const auto constructor = reinterpret_cast<void* (*)(Database*)>(image_ + 0x4F8010);
            Require(constructor(&database) == &database, "constructor returned wrong database");
            Require(database.array.size == expectedSize, "initial logical size changed");
        }
        void* Lookup(std::uintptr_t character, std::uint32_t slot = UINT32_MAX)
        {
            auto* bucket = *reinterpret_cast<Bucket**>(database.prefix + 0x38);
            *bucket = { character, static_cast<std::uint32_t>(character), slot, reinterpret_cast<void*>(1) };
            auto  lookup = reinterpret_cast<void* (*)(Database*, std::uintptr_t)>(image_ + 0x4F8730);
            void* result = lookup(&database, character);
            Require(*reinterpret_cast<std::uint64_t*>(image_ + 0x2FEA048) == 0, "lookup leaked database lock");
            if (!result) {
                Require(bucket->slot == slot, "failed lookup published a slot");
            }
            return result;
        }
        void Fill(std::uint32_t count)
        {
            for (std::uint32_t i = 0; i < count; ++i) {
                Require(Lookup(i + 1) != nullptr, "lookup unexpectedly failed");
            }
        }
        std::uint8_t*           Image() { return image_; }
        std::span<std::uint8_t> ImageSpan() { return { image_, size_ }; }
        std::span<std::uint8_t> Trampoline() { return { image_ + size_, footik::trampolineBytes }; }
        Database                database;

    private:
        std::uint8_t* image_{};
        std::size_t   size_{};
    };

    void Race(Fixture& fixture, bool fixed)
    {
        if (fixed) {
            Require(fixture.Install() == nullptr, "install failed");
        }
        fixture.Construct();
        fixture.Fill(50);
        std::latch   retained(1);
        std::latch   grown(1);
        DWORD        readResult{};
        std::jthread reader([&] {
            void* held = fixture.Lookup(1, 0);
            retained.count_down();
            grown.wait();
            readResult = Probe(held);
        });
        retained.wait();
        void* before = fixture.database.array.data;
        void* added = fixture.Lookup(51);
        grown.count_down();
        reader.join();
        Require(added != nullptr, "51st actor missing");
        Require(fixture.database.array.size == 100, "native growth did not occur");
        if (fixed) {
            Require(readResult == 0 && before == fixture.database.array.data && frees == 0, "fixed reader lost its entry");
            std::cout << "PASS fixed: retained virtual call survived 50->100 growth; same buffer, zero frees\n";
        } else {
            Require(readResult == EXCEPTION_ACCESS_VIOLATION && before != fixture.database.array.data && frees == 1,
                "baseline did not reproduce the freed-buffer access");
            std::cout << "PASS baseline: native 50->100 growth freed held buffer; virtual call raised 0xC0000005\n";
        }
    }

    void Capacity(Fixture& fixture, bool reserveFailure, bool reuse)
    {
        failReserve = reserveFailure;
        Require(fixture.Install() == nullptr, "install failed");
        fixture.Construct();
        const auto count = reserveFailure ? 50U : footik::reserveCount;
        Require(fixture.database.array.capacity == count, "unexpected native capacity");
        fixture.Fill(count);
        void*      held = fixture.database.array.data;
        const auto allocationCount = allocations.size();
        for (std::uint32_t i = 0; i < 100; ++i) {
            Require(fixture.Lookup(count + 1 + i) == nullptr, "full cache did not select native fallback");
        }
        Require(fixture.database.array.size == count && fixture.database.array.data == held &&
                    allocations.size() == allocationCount && frees == 0 && Probe(held) == 0,
            "overflow altered existing entries or reallocated");
        Require(fixture.Lookup(1, 0) == held, "cached actor was lost at capacity");
        if (reuse) {
            static_cast<std::uint8_t*>(held)[0x2E] = 1;
            Require(fixture.Lookup(5000) == held, "free slot was not reused at capacity");
        }
        std::cout << "PASS " << (reuse ? "reuse" : reserveFailure ? "reserve_failure" :
                                                                    "capacity")
                  << ": " << count << " cached actors, 100 safe null fallbacks; existing entry valid, lock released\n";
    }

    void Stress(Fixture& fixture)
    {
        Require(fixture.Install() == nullptr, "install failed");
        fixture.Construct();
        fixture.Fill(50);
        void*                      held = fixture.database.array.data;
        std::latch                 ready(8);
        std::latch                 start(1);
        std::atomic<std::uint32_t> failures{};
        std::vector<std::jthread>  readers;
        for (int i = 0; i < 8; ++i) {
            readers.emplace_back([&] {
                ready.count_down();
                start.wait();
                for (int j = 0; j < 200000; ++j) {
                    if (Probe(held) != 0) {
                        ++failures;
                    }
                }
            });
        }
        ready.wait();
        start.count_down();
        for (std::uint32_t i = 51; i <= 1200; ++i) {
            Require((fixture.Lookup(i) != nullptr) == (i <= 1000), "stress cache boundary incorrect");
        }
        for (auto& reader : readers) {
            reader.join();
        }
        Require(failures == 0 && frees == 0 && held == fixture.database.array.data, "stress stale pointer");
        std::cout << "PASS stress: 1,600,000 retained virtual calls, 8 readers, 19 growths, 200 overflow fallbacks, zero invalid accesses\n";
    }

    struct Faults
    {
        std::uint32_t protectCalls{}, flushCalls{}, failProtect{}, failFlush{};
        bool          persistent{};
    } faults;

    BOOL WINAPI Protect(void* address, SIZE_T size, DWORD protection, PDWORD previous)
    {
        ++faults.protectCalls;
        if (faults.failProtect && (faults.protectCalls == faults.failProtect ||
                                      (faults.persistent && faults.protectCalls > faults.failProtect))) {
            return FALSE;
        }
        return VirtualProtect(address, size, protection, previous);
    }

    BOOL WINAPI Flush(HANDLE process, LPCVOID address, SIZE_T size)
    {
        ++faults.flushCalls;
        if (faults.failFlush && (faults.flushCalls == faults.failFlush ||
                                    (faults.persistent && faults.flushCalls > faults.failFlush))) {
            return FALSE;
        }
        return FlushInstructionCache(process, address, size);
    }

    void Installation(Fixture& fixture, const std::wstring& test)
    {
        auto*                            page = fixture.Image() + 0x4F8000;
        std::array<std::uint8_t, 0x1000> original{};
        std::memcpy(original.data(), page, original.size());
        DWORD previous{};
        Require(VirtualProtect(page, original.size(), PAGE_EXECUTE_READ, &previous) != 0, "cannot protect fixture code");
        if (test == L"protect_failure") {
            faults.failProtect = 1;
        } else if (test == L"trampoline_flush_failure") {
            faults.failFlush = 1;
        } else if (test == L"patch_flush_failure" || test == L"fatal_flush_child") {
            faults.failFlush = 2;
        } else if (test == L"restore_failure" || test == L"fatal_restore_child") {
            faults.failProtect = 2;
        }
        faults.persistent = test.starts_with(L"fatal_");
        const auto error = fixture.Install({ &Protect, &Flush });
        Require(!faults.persistent, "unsafe rollback returned instead of terminating");
        const bool success = test == L"page_protection";
        Require((error == nullptr) == success, "unexpected installation result");
        MEMORY_BASIC_INFORMATION region{};
        Require(VirtualQuery(page, &region, sizeof(region)) == sizeof(region) &&
                    region.Protect == PAGE_EXECUTE_READ,
            "code protection was not restored");
        if (!success) {
            Require(std::memcmp(original.data(), page, original.size()) == 0, "failed install modified code");
            faults = {};
            Require(fixture.Install() == nullptr, "clean retry after rollback failed");
        }
        fixture.Construct();
        Require(fixture.database.array.capacity == footik::reserveCount, "successful patch not callable");
        std::cout << "PASS installation: expected outcome, original RX protection, callable patch after retry\n";
    }

    void Refusal(Fixture& fixture, const std::wstring& test)
    {
        std::array<std::uint8_t, 0x1000>                  originalPage{};
        std::array<std::uint8_t, footik::trampolineBytes> originalTrampoline{};
        std::memcpy(originalPage.data(), fixture.Image() + 0x4F8000, originalPage.size());
        std::memcpy(originalTrampoline.data(), fixture.Trampoline().data(), originalTrampoline.size());
        if (test == L"constructor_mismatch") {
            for (std::size_t offset = 0; offset < 0x126; ++offset) {
                auto& byte = fixture.Image()[footik::vrSites.constructor + offset];
                byte ^= 1;
                Require(fixture.Install() != nullptr, "modified constructor accepted");
                byte ^= 1;
            }
        } else if (test == L"mismatch" || test == L"resize_mismatch") {
            // Mutate each contract, including instructions outside the original short signatures.
            const std::vector<std::size_t> sites = test == L"resize_mismatch" ?
                                                       std::vector<std::size_t>{ footik::resizeAddress, 0x4FA453 } :
                                                       std::vector<std::size_t>{ footik::constructorCall, footik::growthSite, 0x4F892A, 0xA31004 };
            for (const auto rva : sites) {
                auto& byte = fixture.Image()[rva];
                byte ^= 1;
                Require(fixture.Install() != nullptr, "unsafe installation accepted");
                byte ^= 1;
            }
        } else if (test == L"late_install" || test == L"constructing_install") {
            const auto rva = test == L"late_install" ? footik::singletonAddress : footik::constructingSingletonAddress;
            *reinterpret_cast<void**>(fixture.Image() + rva) = reinterpret_cast<void*>(1);
            Require(fixture.Install() != nullptr, "late installation accepted");
            *reinterpret_cast<void**>(fixture.Image() + rva) = nullptr;
        } else if (test == L"bounds") {
            Require(footik::Install(fixture.ImageSpan().first(footik::singletonAddress), fixture.Trampoline()) != nullptr,
                "short image accepted");
            Require(footik::Install(fixture.ImageSpan(), fixture.Trampoline().first(footik::trampolineBytes - 1)) != nullptr,
                "short trampoline accepted");
        } else if (test == L"overlap") {
            Require(footik::Install(fixture.ImageSpan(), { fixture.Image() + 0x4F8000, footik::trampolineBytes }) != nullptr,
                "overlapping trampoline accepted");
        } else if (test == L"trampoline_protection") {
            DWORD previous{};
            Require(VirtualProtect(fixture.Trampoline().data(), 0x1000, PAGE_EXECUTE_READ, &previous) != 0,
                "cannot protect trampoline");
            Require(fixture.Install() != nullptr, "read-only trampoline accepted");
            Require(VirtualProtect(fixture.Trampoline().data(), 0x1000, previous, &previous) != 0,
                "cannot restore trampoline");
        }
        Require(std::memcmp(originalPage.data(), fixture.Image() + 0x4F8000, originalPage.size()) == 0 &&
                    std::memcmp(originalTrampoline.data(), fixture.Trampoline().data(), originalTrampoline.size()) == 0,
            "refusal wrote code or trampoline storage");
        Require(fixture.Install() == nullptr, "refusal altered original code or poisoned retry");
        Require(fixture.Install() != nullptr, "duplicate installation accepted");
        fixture.Construct();
        Require(fixture.database.array.capacity == footik::reserveCount, "retry did not reserve entries");
        std::cout << "PASS refusal: invalid input rejected, clean retry and duplicate rejection\n";
    }

    void TotalFailure(Fixture& fixture)
    {
        failEntries = true;
        Require(fixture.Install() == nullptr, "install failed");
        fixture.Construct(0);
        const auto allocationCount = allocations.size();
        for (std::uint32_t i = 1; i <= 100; ++i) {
            Require(fixture.Lookup(i) == nullptr, "empty cache published an entry");
        }
        Require(!fixture.database.array.data && fixture.database.array.capacity == 0 &&
                    fixture.database.array.size == 0 && allocations.size() == allocationCount && frees == 0,
            "empty cache performed an allocation or changed state");
        std::cout << "PASS total failure: zero-capacity cache returns null with lock released\n";
    }

    std::filesystem::path Executable()
    {
        std::wstring path(32768, L'\0');
        const auto   length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        Require(length != 0 && length < path.size(), "cannot resolve test executable");
        path.resize(length);
        return path;
    }

    void FatalCase(const std::filesystem::path& snapshot, const std::wstring& test)
    {
        const auto   exe = Executable().wstring();
        std::wstring command = L"\"" + exe + L"\" \"" + snapshot.wstring() + L"\" " + test + L"_child";
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        Require(CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                    nullptr, nullptr, &startup, &process) != 0,
            "cannot start rollback death test");
        CloseHandle(process.hThread);
        const auto wait = WaitForSingleObject(process.hProcess, 10000);
        DWORD      code{};
        const bool exited = wait == WAIT_OBJECT_0 && GetExitCodeProcess(process.hProcess, &code);
        if (!exited) {
            TerminateProcess(process.hProcess, 1);
            WaitForSingleObject(process.hProcess, 1000);
        }
        CloseHandle(process.hProcess);
        Require(exited && code == 0xC0000409, "rollback did not produce the expected fast-fail exit");
        std::cout << "PASS fatal rollback: process terminated instead of returning unsafe code\n";
    }

}

int wmain(int argc, wchar_t** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    try {
        Require(argc == 3, "usage: footik_isolated_tests <snapshot> <case>");
        const std::wstring test = argv[2];
        if (test == L"fatal_flush" || test == L"fatal_restore") {
            FatalCase(argv[1], test);
            return 0;
        }
        Fixture fixture(argv[1]);
        if (test == L"baseline" || test == L"fixed") {
            Race(fixture, test == L"fixed");
        } else if (test == L"capacity" || test == L"reserve_failure" || test == L"reuse") {
            Capacity(fixture, test == L"reserve_failure", test == L"reuse");
        } else if (test == L"stress") {
            Stress(fixture);
        } else if (test == L"mismatch" || test == L"constructor_mismatch" || test == L"resize_mismatch" || test == L"late_install" ||
                   test == L"constructing_install" || test == L"bounds" || test == L"overlap" || test == L"trampoline_protection") {
            Refusal(fixture, test);
        } else if (test == L"page_protection" || test == L"protect_failure" || test == L"trampoline_flush_failure" ||
                   test == L"patch_flush_failure" || test == L"restore_failure" || test == L"fatal_flush_child" || test == L"fatal_restore_child") {
            Installation(fixture, test);
        } else if (test == L"total_failure") {
            TotalFailure(fixture);
        } else {
            throw std::runtime_error("unknown test");
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
