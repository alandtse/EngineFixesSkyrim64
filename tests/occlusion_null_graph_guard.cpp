#include "PCH.h"
#include "fixes/occlusion_null_portal_graph_guard.h"

#include <iostream>
#include <stdexcept>

namespace detail = Fixes::OcclusionNullPortalGraphGuard::detail;

namespace
{
    constexpr std::uint64_t kStaleRsi = 0xDEADBEEF00000001;
    constexpr std::uint64_t kEmptyExit = 0xE0E0E0E0E0E0E0E0;

    void Check(bool a_condition, const char* a_message)
    {
        if (!a_condition)
            throw std::runtime_error(a_message);
    }

    struct Entry final : Xbyak::CodeGenerator
    {
        Entry(bool a_graphInR9, std::uintptr_t a_cave)
        {
            push(rsi);
            mov(a_graphInR9 ? r9 : r8, rcx);
            mov(rsi, kStaleRsi);
            mov(rax, a_cave);
            jmp(rax);
        }
    };

    struct Continuation final : Xbyak::CodeGenerator
    {
        Continuation()
        {
            Xbyak::Label empty;
            jz(empty);
            mov(rax, rsi);
            pop(rsi);
            ret();
            L(empty);
            mov(rax, kEmptyExit);
            pop(rsi);
            ret();
        }
    };

    struct FakeGraph
    {
        std::byte padding[detail::kOcclusionShapesOffset]{};
        void*     occlusionShapes{ nullptr };
    };

    void CheckSite(const detail::Site& a_site)
    {
        Continuation                resume;
        detail::NullGraphGuardPatch cave(a_site.graphInR9, reinterpret_cast<std::uintptr_t>(resume.getCode()));
        Entry                       entry(a_site.graphInR9, reinterpret_cast<std::uintptr_t>(cave.getCode()));
        const auto                  run = entry.getCode<std::uint64_t (*)(FakeGraph*)>();

        Check(run(nullptr) == kEmptyExit, "a null portal graph must take the empty-list exit");

        FakeGraph empty;
        Check(run(&empty) == kEmptyExit, "an empty occlusion list must take the empty-list exit");

        int       node = 0;
        FakeGraph populated;
        populated.occlusionShapes = &node;
        Check(run(&populated) == reinterpret_cast<std::uint64_t>(&node), "a populated list must load its head into rsi");
    }

    void CheckSites()
    {
        static_assert(detail::kPatchSize == sizeof(detail::kExpectedLoadViaR8) && detail::kPatchSize == sizeof(detail::kExpectedLoadViaR9));
        static_assert(detail::kBranchSize + detail::kTrailingNopSize == detail::kPatchSize);

        bool sawR8 = false;
        bool sawR9 = false;
        for (const auto& site : detail::kSites) {
            CheckSite(site);
            (site.graphInR9 ? sawR9 : sawR8) = true;
        }
        Check(sawR8 && sawR9, "both register variants must be covered");
    }
}

int main()
{
    try {
        CheckSites();
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
