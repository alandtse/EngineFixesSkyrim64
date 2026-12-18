#pragma once

#include "installed_fixes.h"

namespace Fixes::StuckMouseButtons
{
    namespace detail
    {
        // GFx mouse-state bit N is button N: left, right, middle
        constexpr std::uint32_t kMouseButtonCount = 3;

        class MenuOpenCloseEventSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
        {
        public:
            static MenuOpenCloseEventSink* GetSingleton()
            {
                static MenuOpenCloseEventSink singleton;
                return &singleton;
            }

        private:
            MenuOpenCloseEventSink() = default;
            MenuOpenCloseEventSink(const MenuOpenCloseEventSink&) = delete;
            MenuOpenCloseEventSink& operator=(const MenuOpenCloseEventSink&) = delete;

            static void TrySendMouseUp(RE::IMenu* a_menu, std::uint32_t a_buttonMask)
            {
                auto* cursor = RE::MenuCursor::GetSingleton();
                if (!cursor)
                    return;

                for (std::uint32_t button = 0; button < kMouseButtonCount; ++button) {
                    if (!(a_buttonMask & (1u << button)))
                        continue;

                    RE::GFxMouseEvent mouseUp(
                        RE::GFxEvent::EventType::kMouseUp,
                        button,
                        cursor->GetRuntimeData().cursorPosX,
                        cursor->GetRuntimeData().cursorPosY,
                        0.0f,
                        0);

                    a_menu->uiMovie->HandleEvent(mouseUp);
                }
            }

            RE::BSEventNotifyControl ProcessEvent(
                const RE::MenuOpenCloseEvent* a_event,
                RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
            {
                if (!a_event || !a_event->opening)
                    return RE::BSEventNotifyControl::kContinue;

                SKSE::GetTaskInterface()->AddTask([menuName = std::string(a_event->menuName.c_str())]() {
                    auto* ui = RE::UI::GetSingleton();
                    if (!ui)
                        return;

                    RE::IMenu* openedMenu = nullptr;
                    auto       it = ui->menuMap.find(menuName.c_str());
                    if (it != ui->menuMap.end())
                        openedMenu = it->second.menu.get();

                    for (auto& menuPtr : ui->menuStack) {
                        auto* menu = menuPtr.get();
                        if (!menu || !menu->uiMovie || !menu->UsesCursor() || menu == openedMenu)
                            continue;

                        float         fx = 0.0f, fy = 0.0f;
                        std::uint32_t fButtons = 0;
                        menu->uiMovie->GetMouseState(0, &fx, &fy, &fButtons);

                        if (fButtons == 0)
                            continue;

                        TrySendMouseUp(menu, fButtons);
                        return;
                    }
                });

                return RE::BSEventNotifyControl::kContinue;
            }
        };
    }

    inline void Install()
    {
        RE::UI::GetSingleton()->AddEventSink(detail::MenuOpenCloseEventSink::GetSingleton());
        EF_INSTALLED("StuckMouseButtons"sv, "installed stuck mouse buttons fix"sv);
    }
}
