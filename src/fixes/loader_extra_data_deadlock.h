#pragma once

#include "installed_fixes.h"
#include "util.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstring>
#include <optional>
#include <span>
#include <utility>

namespace Fixes::LoaderExtraDataDeadlock
{
    // A reference's saved extra data is read back under its list's write lock. Taking the body away in there waits for that body's
    // running load, and the load waits for the same lock. The lock is let go for that wait alone.
    namespace detail
    {
        constexpr std::size_t   kTypes = 0xB6;
        constexpr std::uint32_t kWrittenOnce = 0x80000001;
        constexpr std::uint8_t  kCallOpcode = 0xE8;
        constexpr auto          kMinVRAddressLibrary = "0.326.0";

        using Presence = RE::BaseExtraList::PresenceBitfield;
        using Marks = std::span<std::uint8_t, kTypes>;
        using Masks = std::span<const std::uint32_t, kTypes>;

        // The reader marks the types that stood in the list when it began, and adds or removes by those marks. What another thread
        // changed while the lock was open counts as if it had been so from the start.
        inline void LevelMarks(const Presence& a_before, const Presence& a_after, Masks a_masks, std::uint32_t a_saved, Marks a_marks) noexcept
        {
            for (std::uint32_t type = 0; type < kTypes; ++type) {
                const bool stands = a_after.HasType(type);
                if (stands != a_before.HasType(type))
                    a_marks[type] = stands && (a_masks[type] & a_saved) != 0;
            }
        }

        struct FrameLayout
        {
            std::ptrdiff_t       marks;  // from rbp
            std::ptrdiff_t       list;   // from rbp; the load buffer follows it
            const std::uint32_t* masks;
        };

        inline FrameLayout frameLayout{};

        [[nodiscard]] inline std::uintptr_t LockOf(RE::ExtraDataList* a_list) noexcept
        {
            return reinterpret_cast<std::uintptr_t>(a_list) + (REL::Module::IsAtLeast(SKSE::RUNTIME_SSE_1_6_629) ? 0x18 : 0x10);
        }

        [[nodiscard]] inline Presence PresenceOf(RE::ExtraDataList* a_list) noexcept
        {
            const auto* presence = reinterpret_cast<RE::BaseExtraList*>(a_list)->GetPresence();
            return presence ? *presence : Presence{};
        }

        struct Reading
        {
            explicit Reading(std::uintptr_t a_frame) noexcept :
                frame(a_frame),
                list(*reinterpret_cast<RE::ExtraDataList**>(a_frame + frameLayout.list)) {}

            [[nodiscard]] RE::BSReadWriteLock& Lock() const noexcept { return *reinterpret_cast<RE::BSReadWriteLock*>(LockOf(list)); }

            [[nodiscard]] bool WrittenOnceByThisThread() const noexcept
            {
                const auto* words = reinterpret_cast<const volatile std::uint32_t*>(LockOf(list));
                return words[0] == ::GetCurrentThreadId() && words[1] == kWrittenOnce;
            }

            void Open()
            {
                if (opened || !list || !WrittenOnceByThisThread())
                    return;
                before = PresenceOf(list);
                opened = true;
                Lock().UnlockForWrite();
            }

            void Close()
            {
                Lock().LockForWrite();
                const auto* buffer = *reinterpret_cast<const std::byte* const*>(frame + frameLayout.list + sizeof(void*));
                const auto  saved = *reinterpret_cast<const std::uint32_t*>(buffer + 0x40);
                LevelMarks(before, PresenceOf(list), Masks{ frameLayout.masks, kTypes }, saved,
                    Marks{ reinterpret_cast<std::uint8_t*>(frame + frameLayout.marks), kTypes });
            }

            std::uintptr_t     frame;
            RE::ExtraDataList* list;
            Presence           before{};
            bool               opened{ false };
        };

        inline thread_local Reading* reading = nullptr;

        inline void LogOpenedOnce() noexcept
        {
            static std::atomic<bool> told{ false };
            if (told.exchange(true))
                return;
            try {
                logger::info("LoaderExtraDataDeadlock: let a reference's extra data go while its running load is taken back"sv);
            } catch (...) {
            }
        }

        inline REL::Relocation<void(RE::TESObjectREFR*, RE::NiAVObject*, bool)> setBody;
        inline REL::Relocation<void(void*, void*, std::uintptr_t)>              takeTaskBack;

        inline void TakeTaskBack(void* a_manager, void* a_task, std::uintptr_t a_arg)
        {
            if (a_task && reading)
                reading->Open();
            takeTaskBack(a_manager, a_task, a_arg);
        }

        // a_templates: the two templates of the leveled creature entry the reader is filling, or null. Returns where they stand now.
        inline RE::TESActorBase** SetBody(RE::TESObjectREFR* a_ref, RE::NiAVObject* a_body, bool a_queue, std::uintptr_t a_frame, RE::TESActorBase** a_templates)
        {
            std::array<RE::TESActorBase*, 2> saved{};
            if (a_templates)
                saved = { a_templates[0], a_templates[1] };

            Reading     current{ a_frame };
            auto* const outer = std::exchange(reading, &current);
            setBody(a_ref, a_body, a_queue);
            reading = outer;

            if (!current.opened)
                return a_templates;

            current.Close();
            LogOpenedOnce();
            if (!a_templates)
                return a_templates;

            auto* entry = current.list->GetByType<RE::ExtraLeveledCreature>();
            if (!entry) {
                entry = RE::BSExtraData::Create<RE::ExtraLeveledCreature>();
                current.list->Add(entry);
            }
            entry->originalBase = saved[0];
            entry->templateBase = saved[1];
            return std::addressof(entry->originalBase);
        }

        // Stands in for the reader's call: hands on its frame and, at the leveled creature entry, the two registers that point into it.
        struct BodyCall final : Xbyak::CodeGenerator
        {
            BodyCall(std::uintptr_t a_target, const Xbyak::Reg64* a_original, const Xbyak::Reg64* a_template)
            {
                sub(rsp, 0x28);
                mov(r9, rbp);
                if (a_original)
                    mov(ptr[rsp + 0x20], *a_original);
                else
                    mov(qword[rsp + 0x20], 0);
                mov(rax, a_target);
                call(rax);
                add(rsp, 0x28);
                if (a_original) {
                    mov(*a_original, rax);
                    lea(*a_template, ptr[rax + sizeof(void*)]);
                }
                ret();
            }
        };

        struct Layout
        {
            REL::Version                  version;
            std::uint64_t                 reader;
            std::array<std::ptrdiff_t, 3> bodyCalls;  // template gone, template changed, race changed
            std::uint64_t                 setBody;
            std::uint64_t                 takeLoadBack;
            std::array<std::ptrdiff_t, 2> takeTaskCalls;
            std::uint64_t                 takeTaskBack;
        };

        inline constexpr std::array kLayouts{
            Layout{ { 1, 4, 15, 0 }, 11956, { 0x7A1, 0x20BE, 0x2295 }, 12233, 12935, { 0x126, 0x1CF }, 73900 },
            Layout{ { 1, 5, 97, 0 }, 11956, { 0x7A1, 0x20DE, 0x22B5 }, 12233, 12935, { 0x126, 0x1CF }, 73900 },
            Layout{ { 1, 6, 1170, 0 }, 12095, { 0x809, 0x25F4, 0x27F2 }, 12358, 13090, { 0xAD, 0x104 }, 75637 },
            Layout{ { 1, 7, 104, 0 }, 12095, { 0x809, 0x2604, 0x2802 }, 12358, 13090, { 0xAD, 0x104 }, 75637 },
        };

        template <class T>
        [[nodiscard]] T Read(std::uintptr_t a_at) noexcept
        {
            T value;
            std::memcpy(&value, reinterpret_cast<const void*>(a_at), sizeof(T));
            return value;
        }

        [[nodiscard]] inline bool Calls(std::uintptr_t a_site, std::uintptr_t a_target) noexcept
        {
            return Read<std::uint8_t>(a_site) == kCallOpcode && a_site + 5 + static_cast<std::intptr_t>(Read<std::int32_t>(a_site + 1)) == a_target;
        }

        // Reads the frame off the reader's own code: its rbp, the marks it clears, and the table that gives each type its bit in the save.
        [[nodiscard]] inline std::optional<FrameLayout> ReadFrame(std::uintptr_t a_reader, std::uintptr_t a_moduleBase) noexcept
        {
            constexpr std::array<std::uint8_t, 4> kFrame{ 0x48, 0x8D, 0xAC, 0x24 };  // lea rbp, [rsp + disp32]
            constexpr std::array<std::uint8_t, 3> kMarks{ 0x48, 0x8D, 0x4D };        // lea rcx, [rbp + disp8]
            constexpr std::array<std::uint8_t, 3> kMasks{ 0x41, 0x8B, 0x94 };        // mov edx, [base + rcx * 4 + disp32]
            constexpr std::ptrdiff_t              kPushedAndReturn = 8 * 8 + 8;

            const auto matches = [&](std::size_t a_at, const auto& a_bytes) {
                return std::memcmp(reinterpret_cast<const void*>(a_reader + a_at), a_bytes.data(), a_bytes.size()) == 0;
            };
            if (!matches(0x16, kFrame) || !matches(0xA9, kMarks) || !matches(0xEB, kMasks))
                return std::nullopt;
            return FrameLayout{
                .marks = Read<std::int8_t>(a_reader + 0xA9 + kMarks.size()),
                .list = kPushedAndReturn - Read<std::int32_t>(a_reader + 0x16 + kFrame.size()),
                .masks = reinterpret_cast<const std::uint32_t*>(a_moduleBase + Read<std::uint32_t>(a_reader + 0xEB + kMasks.size() + 1))
            };
        }
    }

    inline void Install()
    {
        using namespace Xbyak::util;

        const auto version = REL::Module::get().version();
        const auto layout = std::ranges::find(detail::kLayouts, version, &detail::Layout::version);
        if (layout == detail::kLayouts.end()) {
            logger::warn("LoaderExtraDataDeadlock: not verified on {}, skipped"sv, version.string("."));
            return;
        }

        if (REL::Module::IsVR() && !REL::IDDB::get().IsVRAddressLibraryAtLeastVersion(detail::kMinVRAddressLibrary)) {
            logger::warn("LoaderExtraDataDeadlock: needs VR Address Library {} or later, skipped"sv, detail::kMinVRAddressLibrary);
            return;
        }

        const auto reader = REL::ID(layout->reader).address();
        const auto takeLoadBack = REL::ID(layout->takeLoadBack).address();
        const auto setBody = REL::ID(layout->setBody).address();
        const auto takeTaskBack = REL::ID(layout->takeTaskBack).address();

        const auto frame = detail::ReadFrame(reader, REL::Module::get().base());
        const bool callsMatch =
            std::ranges::all_of(layout->bodyCalls, [&](auto a_at) { return detail::Calls(reader + a_at, setBody); }) &&
            std::ranges::all_of(layout->takeTaskCalls, [&](auto a_at) { return detail::Calls(takeLoadBack + a_at, takeTaskBack); });
        if (!frame || !callsMatch) {
            logger::warn("LoaderExtraDataDeadlock: the code is not what it should be, skipped"sv);
            return;
        }

        detail::frameLayout = *frame;
        detail::setBody = setBody;
        detail::takeTaskBack = takeTaskBack;

        const bool isAE = REL::Module::IsAE();
        const auto target = reinterpret_cast<std::uintptr_t>(&detail::SetBody);
        auto&      trampoline = SKSE::GetTrampoline();

        detail::BodyCall plain{ target, nullptr, nullptr };
        detail::BodyCall leveled{ target, isAE ? &rsi : &r14, isAE ? &rdi : &rbx };
        const auto       plainCode = reinterpret_cast<std::uintptr_t>(trampoline.allocate(plain));
        const auto       leveledCode = reinterpret_cast<std::uintptr_t>(trampoline.allocate(leveled));

        for (const auto at : layout->takeTaskCalls)
            trampoline.write_call<5>(takeLoadBack + at, detail::TakeTaskBack);
        trampoline.write_call<5>(reader + layout->bodyCalls[0], plainCode);
        trampoline.write_call<5>(reader + layout->bodyCalls[1], leveledCode);
        trampoline.write_call<5>(reader + layout->bodyCalls[2], plainCode);

        EF_INSTALLED("LoaderExtraDataDeadlock"sv, "installed loader extra data deadlock fix"sv);
    }
}
