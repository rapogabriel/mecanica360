/**
 * @file GuiTestLifecycle.cpp
 * @brief Encerra a QApplication depois de cada caso Catch2, com Qt ainda ativo.
 */
#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>

#include "GuiTestApp.h"

namespace {
class GuiTestLifecycle final : public Catch::EventListenerBase {
public:
    using Catch::EventListenerBase::EventListenerBase;

    void testCaseEnded(const Catch::TestCaseStats&) override {
        ownedGuiTestApp().reset();
    }
};
}

CATCH_REGISTER_LISTENER(GuiTestLifecycle)
