#pragma once

#include "types/rtc_types.h"

#include <cstdint>

namespace rtc {

/// Buttons that were pressed this frame.
constexpr std::uint32_t BUTTONS_DOWN(std::uint32_t const lastButtons, std::uint32_t const buttons)
{
    return (lastButtons ^ buttons) & buttons;
}

/// Buttons that were released this frame.
constexpr std::uint32_t BUTTONS_UP(std::uint32_t const lastButtons, std::uint32_t const buttons)
{
    return (lastButtons ^ buttons) & lastButtons;
}

/// Logical buttons. Physical keys and gamepad buttons are mapped onto these by CInputManager,
/// so game and camera code never sees a device.
enum EButton : std::uint32_t
{
    kButton_Up    = RTC_SET_BIT(0),
    kButton_Down  = RTC_SET_BIT(1),
    kButton_Left  = RTC_SET_BIT(2),
    kButton_Right = RTC_SET_BIT(3),
    kButton_Start = RTC_SET_BIT(4),
    kButton_Back  = RTC_SET_BIT(5),

    kButton_Jump   = RTC_SET_BIT(6),
    kButton_Action = RTC_SET_BIT(7),
    kButton_Boost  = RTC_SET_BIT(8),
    kButton_Rise   = RTC_SET_BIT(9),
    kButton_Fall   = RTC_SET_BIT(10),
    kButton_Look   = RTC_SET_BIT(11), ///< Mouse look engaged (button held or pointer captured).

    kButton_ApplicationQuit = RTC_SET_BIT(31),
};

/// One pointer axis: absolute position in pixels and movement since last frame.
struct SPointerAxis
{
    int absolute = 0;
    int relative = 0;
};

/// An analog stick in [-1, 1]. +x is right, +y is forward/up.
struct SStick
{
    float x = 0.0f;
    float y = 0.0f;

    [[nodiscard]] float lengthSquared() const { return x * x + y * y; }
};

/// The per-frame state of one logical controller.
struct SControllerData
{
    /// Pointer (mouse) position and movement. Relative movement is only reported while
    /// kButton_Look is held, so the cursor can be used for UI otherwise.
    SPointerAxis pointerX;
    SPointerAxis pointerY;

    /// Movement intent: left stick, or WASD / arrow keys.
    SStick moveStick;
    /// Look rate: right stick. Mouse look arrives through pointerX/pointerY instead.
    SStick lookStick;
    /// Zoom steps this frame: mouse wheel or triggers. Positive zooms in.
    float zoom = 0.0f;

    std::uint32_t buttons     = 0;
    std::uint32_t buttonsUp   = 0;
    std::uint32_t buttonsDown = 0;

    [[nodiscard]] bool isHeld(EButton const button) const { return (buttons & button) != 0; }
    [[nodiscard]] bool wasPressed(EButton const button) const { return (buttonsDown & button) != 0; }
    [[nodiscard]] bool wasReleased(EButton const button) const { return (buttonsUp & button) != 0; }
};

} // namespace rtc
