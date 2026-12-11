#include "PCH.h"
#include "fixes/batchrenderer_shader_technique_uaf.h"

#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
    constexpr std::uintptr_t kModuleBase = 0x140000000;
    constexpr std::uintptr_t kModuleEnd = 0x144000000;
    constexpr std::uint64_t  kArithmeticFlags = 0x8D5;

    struct Result
    {
        std::uint64_t  beforeFlags{};
        std::uint64_t  afterFlags{};
        std::uint64_t  path{};
        std::uintptr_t shader{};
        std::uint64_t  alphaTest{};
    };

    struct Pass
    {
        const std::uintptr_t* shader;
    };

    struct Harness final : Xbyak::CodeGenerator
    {
        Xbyak::Label resume, bail;

        Harness(std::uint32_t a_cachedTechnique, std::uint32_t a_technique, std::uint8_t a_alphaTest)
        {
            Xbyak::Label rebind, finish;
            push(r14);
            push(r15);
            mov(r9, rdx);
            mov(r11, r8);
            mov(r8, 0x123456789ABCDE00ULL | a_alphaTest);
            mov(r15, (std::numeric_limits<std::uint64_t>::max)());
            mov(eax, a_cachedTechnique);
            mov(edx, a_technique);
            cmp(eax, edx);
            pushfq();
            pop(qword[r9 + offsetof(Result, beforeFlags)]);
            jmp(r11);

            L(resume);
            // MOVs between the native comparison and JNZ do not change flags.
            jnz(rebind);
            mov(qword[r9 + offsetof(Result, path)], 0);
            jmp(finish);
            L(rebind);
            mov(qword[r9 + offsetof(Result, path)], 1);
            jmp(finish);
            L(bail);
            mov(qword[r9 + offsetof(Result, path)], 2);
            L(finish);
            pushfq();
            pop(qword[r9 + offsetof(Result, afterFlags)]);
            mov(qword[r9 + offsetof(Result, shader)], r14);
            mov(qword[r9 + offsetof(Result, alphaTest)], r15);
            pop(r15);
            pop(r14);
            ret();
            ready();
        }
    };

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }
}

int main()
{
    try {
        constexpr std::array<std::array<std::uint32_t, 2>, 6> comparisons{ {
            { 0, 0 },
            { 42, 42 },
            { 0, 1 },
            { 1, 0 },
            { 0x7FFFFFFF, 0xFFFFFFFF },
            { 0x80000000, 1 },
        } };
        constexpr std::array<std::uintptr_t, 8>               vtables{
            kModuleBase + 0x1000, 0, kModuleBase - 1, kModuleBase,
            kModuleEnd - 1, kModuleEnd, kModuleEnd + 1, (std::numeric_limits<std::uintptr_t>::max)()
        };
        constexpr std::array<std::uint8_t, 3> alphaTests{ 0, 0x80, 0xFF };
        std::size_t                           checks = 0;
        for (const auto& comparison : comparisons) {
            for (const auto alphaTest : alphaTests) {
                Harness                                                   harness{ comparison[0], comparison[1], alphaTest };
                Fixes::BatchRendererShaderTechniqueUAF::detail::PatchSEVR patch{
                    kModuleBase, kModuleEnd,
                    reinterpret_cast<std::uintptr_t>(harness.resume.getAddress()),
                    reinterpret_cast<std::uintptr_t>(harness.bail.getAddress())
                };
                patch.ready();
                for (const auto vtable : vtables) {
                    const Pass pass{ &vtable };
                    Result     result;
                    harness.getCode<void (*)(const Pass*, Result*, const void*)>()(&pass, &result, patch.getCode());
                    const bool          valid = vtable >= kModuleBase && vtable < kModuleEnd;
                    const std::uint64_t expectedPath = valid ? (comparison[0] == comparison[1] ? 0 : 1) : 2;
                    if (result.path != expectedPath) {
                        std::cerr << "Expected path " << expectedPath << ", got " << result.path
                                  << "; flags before=" << std::hex << result.beforeFlags
                                  << ", after=" << result.afterFlags << '\n';
                    }
                    Check(result.path == expectedPath, "Guard changed cache-hit/miss or invalid-vtable routing");
                    Check(((result.beforeFlags ^ result.afterFlags) & kArithmeticFlags) == 0,
                        "Guard did not preserve arithmetic flags");
                    Check(result.shader == reinterpret_cast<std::uintptr_t>(&vtable), "Displaced shader load changed");
                    Check(result.alphaTest == alphaTest, "Displaced alpha-test load changed");
                    ++checks;
                }
            }
        }
        std::cout << "Passed " << checks << " generated-code cases: cache hits, cache misses, bounds, flags and displaced loads\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
