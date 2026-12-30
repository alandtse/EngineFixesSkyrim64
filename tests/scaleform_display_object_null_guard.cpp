#include "PCH.h"

#include "fixes/scaleform_display_object_null_guard.h"

#include <iostream>
#include <stdexcept>
#include <vector>

namespace detail = Fixes::ScaleformDisplayObjectNullGuard::detail;

namespace
{
    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    void CheckSite(const detail::Layout& a_layout, std::size_t a_call, std::size_t a_cast, std::size_t a_storeType)
    {
        std::vector<std::uint8_t> bytes(a_cast + 9);
        const auto                anchor = reinterpret_cast<std::uintptr_t>(bytes.data());
        const REL::Segment        text{ anchor, anchor, bytes.size() };
        std::memcpy(bytes.data() + a_call - 8, a_layout.conversion.data(), a_layout.conversion.size());
        std::memcpy(bytes.data() + a_storeType, a_layout.storeType.data(), a_layout.storeType.size());
        std::memcpy(bytes.data() + a_cast + 6, "\x48\x8B\x01", 3);

        const auto site = detail::ResolveSite(a_layout, anchor, text);
        Check(site && site->call == anchor + a_call && site->cast == anchor + a_cast && site->storeType == anchor + a_storeType,
            "unexpected cast, continuation or scalar exit");
        Check(!detail::ResolveSite(a_layout, anchor - 1, text), "accepted an out-of-range anchor");
        Check(!detail::ResolveSite(a_layout, anchor, { anchor, anchor, bytes.size() - 1 }), "accepted a truncated cast");
        Check(!detail::ResolveSite(a_layout, anchor, { anchor, anchor, 1 }), "accepted a truncated code section");

        const auto rejectChanges = [&](std::size_t a_offset, std::size_t a_size) {
            for (std::size_t i = a_offset; i < a_offset + a_size; ++i) {
                bytes[i] ^= 1;
                Check(!detail::ResolveSite(a_layout, anchor, text), "accepted an altered instruction or branch target");
                bytes[i] ^= 1;
            }
        };
        rejectChanges(a_call - 8, a_layout.conversion.size());
        rejectChanges(a_storeType, a_layout.storeType.size());
        rejectChanges(a_cast + 6, 3);
    }

    struct Object
    {
        void* display;
        int   calls{};
    };

    void* Cast(Object* a_object)
    {
        ++a_object->calls;
        return a_object->display;
    }

    struct Converter final : Xbyak::CodeGenerator
    {
        detail::Site site{};

        explicit Converter(const detail::Layout& a_layout)
        {
            const bool   typeInEDI = a_layout.TypeInEDI();
            const auto&  output = typeInEDI ? rbx : r14;
            const auto&  type = typeInEDI ? edi : ebx;
            Xbyak::Label done;
            push(rbx);
            push(rdi);
            push(r14);
            sub(rsp, 0x20);
            mov(output, rdx);
            mov(type, 8);
            site.call = getCurr<std::uintptr_t>();
            site.cast = reinterpret_cast<std::uintptr_t>(&Cast);
            db(a_layout.conversion.data() + detail::kCastOffset, detail::kCallSize);
            jmp(done);
            site.storeType = getCurr<std::uintptr_t>();
            mov(dword[output + 8], type);
            xor_(eax, eax);
            L(done);
            add(rsp, 0x20);
            pop(r14);
            pop(rdi);
            pop(rbx);
            ret();
            ready();
        }
    };

    void CheckConversion(const detail::Layout& a_layout)
    {
        Converter        converter(a_layout);
        SKSE::Trampoline trampoline;
        Check(!detail::WritePatch(a_layout, converter.site, trampoline), "accepted an empty trampoline");
        trampoline.set_trampoline(converter.getCurr<void*>(), 256);
        Check(detail::WritePatch(a_layout, converter.site, trampoline), "failed to install the guard");
        Check(!detail::WritePatch(a_layout, converter.site, trampoline), "overwrote a patched call");

        const auto   convert = converter.getCode<void* (*)(Object*, RE::GFxValue*)>();
        RE::GFxValue out(42.0);
        Check(!convert(nullptr, &out) && out.IsUndefined(), "a missing handle must bypass the cast and yield undefined");

        Object wrongType{ nullptr };
        out.SetNumber(42.0);
        Check(!convert(&wrongType, &out) && wrongType.calls == 1 && out.IsUndefined(), "a failed cast must yield undefined");

        int    display = 0;
        Object valid{ &display };
        out.SetNumber(42.0);
        Check(convert(&valid, &out) == &display && valid.calls == 1 && out.IsNumber() && out.GetNumber() == 42.0,
            "the managed continuation must receive the cast result without taking the scalar exit");
    }
}

int main()
{
    try {
        constexpr auto* se = detail::LayoutFor(SKSE::RUNTIME_SSE_1_5_97);
        constexpr auto* vr = detail::LayoutFor(SKSE::RUNTIME_VR_1_4_15);
        constexpr auto* ae1170 = detail::LayoutFor(SKSE::RUNTIME_SSE_1_6_1170);
        constexpr auto* ae17104 = detail::LayoutFor(SKSE::RUNTIME_SSE_1_7_104);
        static_assert(se && vr && ae1170 && ae17104);
        static_assert(se->TypeInEDI() && vr->TypeInEDI() && !ae1170->TypeInEDI() && !ae17104->TypeInEDI());
        static_assert(!detail::LayoutFor(SKSE::RUNTIME_SSE_1_6_1170_GOG));
        static_assert(!detail::LayoutFor(SKSE::RUNTIME_SSE_1_7_99));
        CheckSite(*se, 0x237, 0x23960, 0xBD);
        CheckSite(*vr, 0x237, 0x23B10, 0xBD);
        CheckSite(*ae1170, 0x266, 0x29CA0, 0xA5);
        CheckSite(*ae17104, 0x266, 0x21030, 0xA5);
        CheckConversion(*se);
        CheckConversion(*vr);
        CheckConversion(*ae1170);
        CheckConversion(*ae17104);
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
