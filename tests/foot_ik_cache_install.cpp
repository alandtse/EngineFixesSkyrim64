#include "PCH.h"
#include "fixes/foot_ik_cache_lifetime.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
    void Check(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    struct LibraryFixture
    {
        std::filesystem::path path;
        explicit LibraryFixture(const std::filesystem::path& directory) :
            path(directory / ("foot-ik-install-" + std::to_string(GetCurrentProcessId()) + ".csv"))
        {}
        ~LibraryFixture()
        {
            REL::IDDB::reset();
            std::error_code error;
            std::filesystem::remove(path, error);
            if (error)
                std::cerr << "Cannot remove test library: " << error.message() << '\n';
        }
        void Load(bool complete)
        {
            std::ofstream file(path);
            file << "id,offset\n"
                 << (complete ? 3 : 2) << ",0.317.0\n"
                 << "31978,4f8010\n31988,4f8730\n";
            if (complete)
                file << "32017,4fa3e0\n";
            file.close();
            Check(!file.fail(), "cannot write test library");
            // Isolate CommonLib's shared mapping from an installed game's address library.
            const auto         pid = GetCurrentProcessId();
            const REL::Version mappingVersion{ 0, 0, static_cast<std::uint16_t>(pid >> 16), static_cast<std::uint16_t>(pid) };
            Check(REL::IDDB::inject(path.wstring(), REL::IDDB::Format::VR, mappingVersion), "cannot inject test library");
        }
    };

    void CheckSkipped()
    {
        auto&      trampoline = SKSE::GetTrampoline();
        const auto used = trampoline.allocated_size();
        Fixes::FootIkCacheLifetime::Install();
        Check(trampoline.allocated_size() == used, "skipped fix consumed trampoline storage");
        Check(!InstalledFixes::IsInstalled("FootIkCacheLifetime"), "skipped fix reported installation");
    }
}

int main(int argc, char** argv)
{
    try {
        Check(argc == 2, "expected fixture directory");
        for (const auto version : { REL::Version{ 1, 5, 97, 0 }, REL::Version{ 1, 6, 1170, 0 },
                 REL::Version{ 1, 7, 104, 0 }, REL::Version{ 1, 4, 16, 0 } }) {
            Check(REL::Module::mock(version), "cannot mock runtime");
            // No address library or module image exists: an attempted lookup would fail.
            CheckSkipped();
        }
        Check(REL::Module::mock(SKSE::RUNTIME_VR_1_4_15), "cannot mock VR runtime");
        LibraryFixture library(argv[1]);
        library.Load(false);
        CheckSkipped();
        library.Load(true);
        Fixes::FootIkCacheLifetime::detail::Sites sites{};
        Check(Fixes::FootIkCacheLifetime::detail::ResolveSites(REL::Offset2ID{}, sites), "complete mappings were not loaded");
        CheckSkipped();
        std::array<std::byte, Fixes::FootIkCacheLifetime::detail::trampolineBytes> storage{};
        auto&                                                                      trampoline = SKSE::GetTrampoline();
        trampoline.set_trampoline(storage.data(), storage.size());
        (void)trampoline.allocate(1);
        CheckSkipped();
        trampoline.set_trampoline(nullptr, 0);
        std::cout << "PASS: production installer runtime gates, missing mappings and exhausted trampoline\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
