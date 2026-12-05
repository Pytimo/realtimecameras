#include "rtc_test.h"

#include "input/cinputmanager.h"

using namespace rtc;

namespace {
constexpr float kDt = 1.0f / 60.0f;
}

RTC_TEST(input_maps_keys_to_buttons_with_edges)
{
    CInputManager input;
    input.keyDown(EKey::Space);
    input.update(kDt);
    SControllerData const& pad = input.getPrimaryController();
    RTC_CHECK(pad.isHeld(kButton_Jump));
    RTC_CHECK(pad.wasPressed(kButton_Jump));
    RTC_CHECK(input.wasKeyPressed(EKey::Space));

    input.keyDown(EKey::Space); // auto-repeat: still held, no new edge
    input.update(kDt);
    RTC_CHECK(pad.isHeld(kButton_Jump));
    RTC_CHECK(!pad.wasPressed(kButton_Jump));
    RTC_CHECK(!input.wasKeyPressed(EKey::Space));

    input.keyUp(EKey::Space);
    input.update(kDt);
    RTC_CHECK(!pad.isHeld(kButton_Jump));
    RTC_CHECK(pad.wasReleased(kButton_Jump));
}

RTC_TEST(input_builds_a_normalised_move_stick)
{
    CInputManager input;
    input.keyDown(EKey::W);
    input.keyDown(EKey::D);
    input.update(kDt);
    SControllerData const& pad = input.getPrimaryController();
    RTC_CHECK_NEAR(pad.moveStick.x, 0.7071, 1e-3);
    RTC_CHECK_NEAR(pad.moveStick.y, 0.7071, 1e-3);

    input.releaseAll();
    input.gamepadAxis(EGamepadAxis::LeftY, 0.1f); // inside the dead zone
    input.update(kDt);
    RTC_CHECK_NEAR(pad.moveStick.y, 0.0, 1e-6);

    input.gamepadAxis(EGamepadAxis::LeftY, 1.0f);
    input.update(kDt);
    RTC_CHECK_NEAR(pad.moveStick.y, 1.0, 1e-6);
}

RTC_TEST(mouse_look_needs_the_look_button_or_capture)
{
    CInputManager          input;
    SControllerData const& pad = input.getPrimaryController();

    input.mouseMoved(100, 100, 12, -4);
    input.update(kDt);
    RTC_CHECK(pad.pointerX.relative == 0); // just moving the cursor
    RTC_CHECK(pad.pointerX.absolute == 100);

    input.mouseButton(EMouseButton::Right, true);
    input.mouseMoved(110, 96, 10, -4);
    input.update(kDt);
    RTC_CHECK(pad.isHeld(kButton_Look));
    RTC_CHECK(pad.pointerX.relative == 10 && pad.pointerY.relative == -4);

    input.mouseButton(EMouseButton::Right, false);
    input.setMouseCaptured(true);
    input.mouseMoved(110, 96, 3, 0);
    input.mouseWheel(2.0f);
    input.update(kDt);
    RTC_CHECK(pad.pointerX.relative == 3);
    RTC_CHECK_NEAR(pad.zoom, 2.0, 1e-6);
}

RTC_TEST(input_bindings_can_be_changed)
{
    CInputManager input;
    input.unbindKey(EKey::Space);
    input.bindKey(EKey::J, kButton_Jump);
    input.bindGamepadButton(EGamepadButton::North, kButton_Action);

    input.keyDown(EKey::Space);
    input.keyDown(EKey::J);
    input.gamepadButton(EGamepadButton::North, true);
    input.update(kDt);
    SControllerData const& pad = input.getPrimaryController();
    RTC_CHECK(pad.isHeld(kButton_Jump));
    RTC_CHECK(pad.isHeld(kButton_Action));

    input.keyUp(EKey::J);
    input.update(kDt);
    RTC_CHECK(!pad.isHeld(kButton_Jump)); // Space no longer jumps
}
