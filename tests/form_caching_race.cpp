#include "PCH.h"
#include "patches/form_caching.h"

#include <atomic>
#include <cstdint>
#include <iostream>
#include <shared_mutex>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <vector>

namespace detail = Patches::FormCaching::detail;

namespace
{
    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    RE::TESForm* FakeForm(std::uintptr_t a_tag)
    {
        return reinterpret_cast<RE::TESForm*>(a_tag << 4);
    }

    void ClearAllCaches()
    {
        for (auto& map : detail::g_formCache)
            map.clear();
        Patches::TreeLodReferenceCaching::detail::ClearCache();
    }

    struct RaceFixture
    {
        std::shared_mutex lock;
        std::uint8_t      master{ 0 };
        std::uint32_t     base{ 0 };
        RE::TESForm*      expectedBeforeUnlock{ nullptr };
        std::atomic<bool> unlockObservedCached{ false };
        std::atomic<bool> unlockReady{ false };
        std::atomic<bool> writerDone{ false };
    };

    // Verifies the cache was populated before the read lock is released, then holds
    // ~Guard until the writer finishes after unlock; if emplace ran outside the lock,
    // both the pre-unlock check and the post-writer cache check deterministically fail.
    struct TrackingReadGuard
    {
        RaceFixture& fixture;

        explicit TrackingReadGuard(RaceFixture& a_fixture) :
            fixture(a_fixture)
        {
            fixture.lock.lock_shared();
        }

        ~TrackingReadGuard()
        {
            {
                detail::HashMap::const_accessor a;
                if (detail::g_formCache[fixture.master].find(a, fixture.base) && a->second == fixture.expectedBeforeUnlock) {
                    fixture.unlockObservedCached.store(true, std::memory_order_release);
                }
            }
            fixture.lock.unlock_shared();
            fixture.unlockReady.store(true, std::memory_order_release);
            while (!fixture.writerDone.load(std::memory_order_acquire))
                std::this_thread::yield();
        }
    };

    void TestMissDeleteRace()
    {
        ClearAllCaches();

        constexpr RE::FormID    kId = 0xFF002306;
        constexpr std::uint8_t  kMaster = 0xFF;
        constexpr std::uint32_t kBase = 0x002306;
        auto* const             form = FakeForm(0x1001);

        RaceFixture fixture;
        fixture.master = kMaster;
        fixture.base = kBase;
        fixture.expectedBeforeUnlock = form;

        std::unordered_map<RE::FormID, RE::TESForm*> allForms{ { kId, form } };
        RE::TESForm*                                 readerResult = nullptr;

        std::thread reader([&]() {
            readerResult = detail::LookupFormCached<TrackingReadGuard>(
                kId,
                [&]() -> RaceFixture& { return fixture; },
                [&](RE::FormID a_id) -> RE::TESForm* {
                    auto it = allForms.find(a_id);
                    return it != allForms.end() ? it->second : nullptr;
                });
        });

        std::thread writer([&]() {
            while (!fixture.unlockReady.load(std::memory_order_acquire))
                std::this_thread::yield();

            std::unique_lock guard{ fixture.lock };
            allForms.erase(kId);
            RE::FormID id = kId;
            detail::OnFormRemoved(&id, true);
            fixture.writerDone.store(true, std::memory_order_release);
        });

        reader.join();
        writer.join();

        Check(readerResult == form, "reader did not receive the form that existed when it read");
        Check(fixture.unlockObservedCached.load(std::memory_order_acquire), "g_formCache was not populated before read lock release");

        detail::HashMap::const_accessor a;
        Check(!detail::g_formCache[kMaster].find(a, kBase), "deleted form pointer remained in g_formCache after RemoveAt");

        auto* const after = detail::LookupFormCached<std::shared_lock<std::shared_mutex>>(
            kId,
            [&]() -> std::shared_mutex& { return fixture.lock; },
            [&](RE::FormID a_id) -> RE::TESForm* {
                auto it = allForms.find(a_id);
                return it != allForms.end() ? it->second : nullptr;
            });
        Check(after == nullptr, "lookup after delete returned a stale pointer");
    }

    void TestMissReplaceRace()
    {
        ClearAllCaches();

        constexpr RE::FormID    kId = 0xFF002307;
        constexpr std::uint8_t  kMaster = 0xFF;
        constexpr std::uint32_t kBase = 0x002307;
        auto* const             formOld = FakeForm(0x2001);
        auto* const             formNew = FakeForm(0x2002);

        RaceFixture fixture;
        fixture.master = kMaster;
        fixture.base = kBase;
        fixture.expectedBeforeUnlock = formOld;

        std::unordered_map<RE::FormID, RE::TESForm*> allForms{ { kId, formOld } };
        RE::TESForm*                                 readerResult = nullptr;

        std::thread reader([&]() {
            readerResult = detail::LookupFormCached<TrackingReadGuard>(
                kId,
                [&]() -> RaceFixture& { return fixture; },
                [&](RE::FormID a_id) -> RE::TESForm* {
                    auto it = allForms.find(a_id);
                    return it != allForms.end() ? it->second : nullptr;
                });
        });

        std::thread writer([&]() {
            while (!fixture.unlockReady.load(std::memory_order_acquire))
                std::this_thread::yield();

            std::unique_lock guard{ fixture.lock };
            allForms[kId] = formNew;
            RE::FormID id = kId;
            detail::OnFormSet(&id, formNew);
            fixture.writerDone.store(true, std::memory_order_release);
        });

        reader.join();
        writer.join();

        Check(readerResult == formOld, "reader did not receive formOld");
        Check(fixture.unlockObservedCached.load(std::memory_order_acquire), "g_formCache was not populated before read lock release");

        detail::HashMap::const_accessor a;
        Check(detail::g_formCache[kMaster].find(a, kBase), "replaced form missing from g_formCache");
        Check(a->second == formNew, "stale formOld overwrote formNew in g_formCache");
    }

    void TestConcurrentStress()
    {
        ClearAllCaches();

        constexpr std::uint32_t kSlots = 64;
        constexpr std::uint32_t kCycles = 25000;
        constexpr std::uint8_t  kMaster = 0xFF;

        std::shared_mutex                            lock;
        std::unordered_map<RE::FormID, RE::TESForm*> allForms;
        std::atomic<bool>                            done{ false };

        auto readerFn = [&](std::uint32_t a_seed) {
            std::uint32_t state = a_seed;
            while (!done.load(std::memory_order_relaxed)) {
                state = state * 1664525u + 1013904223u;
                const RE::FormID id = (static_cast<RE::FormID>(kMaster) << 24) | (state & (kSlots - 1));
                (void)detail::LookupFormCached<std::shared_lock<std::shared_mutex>>(
                    id,
                    [&]() -> std::shared_mutex& { return lock; },
                    [&](RE::FormID a_id) -> RE::TESForm* {
                        auto it = allForms.find(a_id);
                        return it != allForms.end() ? it->second : nullptr;
                    });
            }
        };

        std::vector<std::thread> readers;
        readers.emplace_back(readerFn, 1u);
        readers.emplace_back(readerFn, 2u);
        readers.emplace_back(readerFn, 3u);

        std::uint64_t nextTag = 0x10000;
        for (std::uint32_t i = 0; i < kCycles; ++i) {
            const std::uint32_t base = i & (kSlots - 1);
            RE::FormID          id = (static_cast<RE::FormID>(kMaster) << 24) | base;
            auto* const         form = FakeForm(++nextTag);

            {
                std::unique_lock guard{ lock };
                allForms[id] = form;
                if ((i & 3u) != 0) {
                    detail::OnFormSet(&id, form);
                }
            }

            if ((i & 7u) == 0) {
                auto* const      replacement = FakeForm(++nextTag);
                std::unique_lock guard{ lock };
                allForms[id] = replacement;
                detail::OnFormSet(&id, replacement);
            }

            // Leave odd slots alive on the final pass to verify replacements as well as deletions.
            if (i + kSlots < kCycles || (base & 1u) == 0) {
                std::unique_lock guard{ lock };
                const bool       erased = allForms.erase(id) > 0;
                detail::OnFormRemoved(&id, erased);
            }
        }

        done.store(true, std::memory_order_relaxed);
        for (auto& t : readers)
            t.join();

        std::uint32_t liveChecked = 0;
        for (std::uint32_t base = 0; base < kSlots; ++base) {
            const RE::FormID                id = (static_cast<RE::FormID>(kMaster) << 24) | base;
            const auto                      it = allForms.find(id);
            detail::HashMap::const_accessor a;
            const bool                      cached = detail::g_formCache[kMaster].find(a, base);
            if (it == allForms.end()) {
                Check(!cached, "g_formCache retained a deleted form pointer after stress");
            } else {
                Check(!cached || a->second == it->second, "g_formCache retained a stale replaced pointer after stress");
                ++liveChecked;
            }
        }
        Check(liveChecked == kSlots / 2, "unexpected surviving slot count");
    }
}

int main()
{
    try {
        TestMissDeleteRace();
        TestMissReplaceRace();
        TestConcurrentStress();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
