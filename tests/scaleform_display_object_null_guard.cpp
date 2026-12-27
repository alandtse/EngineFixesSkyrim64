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

    void CheckSite()
    {
        constexpr std::uintptr_t  anchorRva = 0xF24510;
        constexpr std::uintptr_t  castRva = 0xF48510;
        std::vector<std::uint8_t> bytes(castRva - anchorRva + 1);
        const auto                anchor = reinterpret_cast<std::uintptr_t>(bytes.data());
        const REL::Segment        text{ anchor, anchor, bytes.size() };
        const auto                at = [&](std::uintptr_t a_rva) { return anchor + (a_rva - anchorRva); };
        std::memcpy(bytes.data() + (0xF24C2F - anchorRva), detail::kConversion, sizeof(detail::kConversion));
        std::memcpy(bytes.data() + (0xF24ABD - anchorRva), detail::kStoreType, sizeof(detail::kStoreType));

        const auto site = detail::ResolveSite(anchor, text);
        Check(site && site->call == at(0xF24C37) && site->cast == at(castRva) &&
                  site->call + detail::kCallSize == at(0xF24C3C) && site->storeType == at(0xF24ABD),
            "unexpected VR cast, continuation or scalar exit");
        Check(!detail::ResolveSite(anchor - 1, text), "accepted an out-of-range anchor");
        Check(!detail::ResolveSite(anchor, { anchor, anchor, bytes.size() - 1 }), "accepted a cast outside the code section");
        Check(!detail::ResolveSite(anchor, { anchor, anchor, 1 }), "accepted a truncated code section");

        for (auto offset : { 0xF24C2F, 0xF24C34, 0xF24C37, 0xF24C38, 0xF24C3C, 0xF24ABD, 0xF24AC1 }) {
            auto& byte = bytes[offset - anchorRva];
            byte ^= 1;
            Check(!detail::ResolveSite(anchor, text), "accepted an altered instruction or branch target");
            byte ^= 1;
        }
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

    // Model the two native continuations. Only the managed path consumes the cast result in RAX.
    struct Exits final : Xbyak::CodeGenerator
    {
        std::size_t storeType;

        Exits()
        {
            Xbyak::Label done;
            mov(dword[rbx + 8], 0x48);
            mov(ptr[rbx + 0x10], rax);
            jmp(done);
            storeType = getSize();
            mov(dword[rbx + 8], edi);
            L(done);
            add(rsp, 0x28);
            pop(rdi);
            pop(rbx);
            ret();
        }
    };

    struct Entry final : Xbyak::CodeGenerator
    {
        explicit Entry(const void* a_patch)
        {
            push(rbx);
            push(rdi);
            sub(rsp, 0x28);
            mov(rbx, rdx);
            mov(edi, 8);
            mov(rax, reinterpret_cast<std::uintptr_t>(a_patch));
            jmp(rax);
        }
    };

    void CheckConversion()
    {
        Exits         exits;
        const auto    resume = reinterpret_cast<std::uintptr_t>(exits.getCode());
        detail::Patch patch({ resume - detail::kCallSize, reinterpret_cast<std::uintptr_t>(&Cast), resume + exits.storeType });
        patch.ready();
        Entry entry(patch.getCode());
        struct Output
        {
            void*         context{};
            std::uint32_t type{};
            void*         payload{};
        };
        const auto convert = entry.getCode<void (*)(Object*, Output*)>();
        int        marker = 0;
        Output     out{ nullptr, 0x48, &marker };
        convert(nullptr, &out);
        Check(out.type == 0 && out.payload == &marker, "a missing handle must bypass both the cast and managed output");

        Object wrongType{ nullptr };
        out.type = 0x48;
        convert(&wrongType, &out);
        Check(wrongType.calls == 1 && out.type == 0 && out.payload == &marker, "a failed cast must yield undefined");

        int    display = 0;
        Object valid{ &display };
        convert(&valid, &out);
        Check(valid.calls == 1 && out.type == 0x48 && out.payload == &display, "the native path must receive the cast result");
    }
}

int main()
{
    try {
        CheckSite();
        CheckConversion();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
