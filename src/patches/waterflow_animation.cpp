#include "waterflow_animation.h"

namespace Patches::WaterflowAnimation::detail
{
    bool PatchWaterflowAnimation()
    {
        REL::Relocation waterShaderSetupMaterialTarget{ RELOCATION_ID(100602, 107363), VAR_NUM(0x4A9, 0x4BC, 0x4bb) };

        constexpr std::array<std::uint8_t, 6> storeSEVR{ 0xF3, 0x0F, 0x11, 0x4C, 0x82, 0x0C };
        constexpr std::array<std::uint8_t, 7> storeAE{ 0xF3, 0x41, 0x0F, 0x11, 0x44, 0x82, 0x0C };
        constexpr std::size_t                 loadSize = 8;

        const auto storeAddress = waterShaderSetupMaterialTarget.address() + loadSize;
        if (!(REL::Module::IsAE() ? REL::verify_code(storeAddress, storeAE) : REL::verify_code(storeAddress, storeSEVR))) {
            logger::warn("waterflow animation: unexpected bytes at the water shader site, skipping"sv);
            return false;
        }

        // patch the main game loop to also update our timer
        {
            REL::Relocation mainLoopTarget{ RELOCATION_ID(35565, 36564), VAR_NUM(0x252, 0x26B, 0x2c4) };

            struct MainUpdateCode : Xbyak::CodeGenerator
            {
                explicit MainUpdateCode(const std::uintptr_t a_addr)
                {
                    Xbyak::Label retnLabel;
                    Xbyak::Label funcLabel;
                    Xbyak::Label applicationRunTimeLabel;

                    sub(rsp, 0x20);
                    call(ptr[rip + funcLabel]);
                    add(rsp, 0x20);

                    // orig code
                    mov(rdx, ptr[rip + applicationRunTimeLabel]);
                    mov(edx, dword[rdx]);

                    jmp(ptr[rip + retnLabel]);

                    L(funcLabel);
                    dq(SKSE::stl::unrestricted_cast<uintptr_t>(update_timer));

                    L(retnLabel);
                    dq(a_addr + 0x6);

                    L(applicationRunTimeLabel);
                    dq(g_ApplicationRunTime.address());
                }
            };

            MainUpdateCode p(mainLoopTarget.address());
            p.ready();

            auto& trampoline = SKSE::GetTrampoline();
            trampoline.write_branch<6>(mainLoopTarget.address(), trampoline.allocate(p));
        }

        // patch the water shader to use our timer
        // 107363
        {
            struct WaterShaderCode : Xbyak::CodeGenerator
            {
                explicit WaterShaderCode(const std::uintptr_t a_addr)
                {
                    Xbyak::Label retnLabel;
                    Xbyak::Label timerLabel;

                    // enter 14E167C
                    // .text:000000014141CE5C                 movss   xmm0, cs:dword_141EA2E40
                    // .text:000000014141CE64                 movss   dword ptr [r10+rax*4+0Ch], xmm0
                    mov(r9, ptr[rip + timerLabel]);  // r9 is safe to use, unused again until .text:000000014130E13C                 mov     r9, r12
                    if (REL::Module::IsAE()) {
                        movss(xmm0, dword[r9]);
                        movss(dword[r10 + rax * 4 + 0xC], xmm0);
                    } else {
                        movss(xmm1, dword[r9]);
                        movss(dword[rdx + rax * 4 + 0xC], xmm1);
                    }
                    // exit 14E168B
                    jmp(ptr[rip + retnLabel]);

                    L(retnLabel);
                    dq(a_addr + (REL::Module::IsAE() ? 0xF : 0xE));

                    L(timerLabel);
                    dq(SKSE::stl::unrestricted_cast<std::uintptr_t>(&g_Timer));
                }
            };

            WaterShaderCode p(waterShaderSetupMaterialTarget.address());
            p.ready();

            auto& trampoline = SKSE::GetTrampoline();
            trampoline.write_branch<6>(waterShaderSetupMaterialTarget.address(), trampoline.allocate(p));
        }

        return true;
    }
}
