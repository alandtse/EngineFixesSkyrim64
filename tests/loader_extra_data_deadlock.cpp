#include "PCH.h"

#include "fixes/loader_extra_data_deadlock.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

namespace detail = Fixes::LoaderExtraDataDeadlock::detail;

namespace
{
    constexpr std::uintptr_t kFrame = 0x1234567890;
    constexpr std::uint32_t  kSaved = 0x10;

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    struct Seen
    {
        void*          ref;
        void*          body;
        bool           queue;
        std::uintptr_t frame;
        void*          templates;
    };

    Seen  seen{};
    void* answer = nullptr;

    void* Target(void* a_ref, void* a_body, bool a_queue, std::uintptr_t a_frame, void* a_templates)
    {
        seen = { a_ref, a_body, a_queue, a_frame, a_templates };
        return answer;
    }

    // Calls the stand-in the way the reader does and gives back its two registers.
    struct Caller final : Xbyak::CodeGenerator
    {
        Caller(std::uintptr_t a_call, const Xbyak::Reg64& a_original, const Xbyak::Reg64& a_template)
        {
            const std::array kept{ rbx, rbp, rsi, rdi, r12, r14 };
            for (const auto& reg : kept)
                push(reg);
            sub(rsp, 0x28);
            mov(r12, r9);
            mov(a_original, ptr[r12]);
            mov(a_template, ptr[r12 + 8]);
            mov(rbp, kFrame);
            mov(rax, a_call);
            call(rax);
            mov(ptr[r12], a_original);
            mov(ptr[r12 + 8], a_template);
            add(rsp, 0x28);
            for (auto it = kept.rbegin(); it != kept.rend(); ++it)
                pop(*it);
            ret();
        }
    };

    void TestCall(bool a_isAE, bool a_leveled)
    {
        using namespace Xbyak::util;
        const auto& original = a_isAE ? rsi : r14;
        const auto& changed = a_isAE ? rdi : rbx;

        std::array<int, 4>           things{};
        std::array<std::uint8_t, 32> entry{}, remade{};
        answer = a_leveled ? remade.data() : nullptr;

        detail::BodyCall stand{ reinterpret_cast<std::uintptr_t>(&Target), a_leveled ? &original : nullptr, a_leveled ? &changed : nullptr };
        Caller           caller{ reinterpret_cast<std::uintptr_t>(stand.getCode()), original, changed };

        std::array<void*, 2> registers{ entry.data(), entry.data() + 8 };
        caller.getCode<void (*)(void*, void*, bool, void**)>()(&things[0], &things[1], true, registers.data());

        Check(seen.ref == &things[0] && seen.body == &things[1] && seen.queue, "the call's own arguments did not arrive");
        Check(seen.frame == kFrame, "the frame did not arrive");
        Check(seen.templates == (a_leveled ? entry.data() : nullptr), "the entry did not arrive");
        const auto* stands = a_leveled ? remade.data() : entry.data();
        Check(registers[0] == stands && registers[1] == stands + 8, "the registers do not point where the entry stands");
    }

    void TestMarks()
    {
        std::array<std::uint32_t, detail::kTypes> masks{};
        std::array<std::uint8_t, detail::kTypes>  marks{};
        detail::Presence                          before{}, after{};

        const auto type = [&](std::uint32_t a_type, bool a_before, bool a_after, bool a_marked, std::uint32_t a_mask) {
            before.MarkType(a_type, !a_before);
            after.MarkType(a_type, !a_after);
            marks[a_type] = a_marked;
            masks[a_type] = a_mask;
        };
        type(0x01, true, true, true, kSaved);    // stands, not read yet
        type(0x02, true, true, false, kSaved);   // stands, already read
        type(0x2D, true, false, true, kSaved);   // taken off meanwhile
        type(0x3C, false, true, false, kSaved);  // put in meanwhile
        type(0x40, false, true, false, 0x20);    // put in, but not of this save's kinds
        type(0xB5, false, true, false, kSaved);  // the last one

        detail::LevelMarks(before, after, masks, kSaved, marks);

        Check(marks[0x01] == 1, "a type that stands lost its mark");
        Check(marks[0x02] == 0, "a type already read was marked again");
        Check(marks[0x2D] == 0, "a type taken off meanwhile kept its mark");
        Check(marks[0x3C] == 1, "a type put in meanwhile has no mark");
        Check(marks[0x40] == 0, "a type the save does not hold was marked");
        Check(marks[0xB5] == 1, "the last type was left out");
        Check(std::ranges::count(marks, 1) == 3, "a type nobody touched changed");
    }
}

int main()
{
    try {
        TestMarks();
        for (const bool isAE : { false, true }) {
            TestCall(isAE, false);
            TestCall(isAE, true);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
