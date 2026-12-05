#pragma once

#include <cstdint>

namespace rtc {

/// Keyboard keys, independent of any windowing or input library. An engine adapter
/// translates its own key codes into these (see ogre/ogrebitesinput.cpp for OGRE/SDL2).
enum class EKey : std::uint16_t
{
    Unknown,

    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    Num0,
    Num1,
    Num2,
    Num3,
    Num4,
    Num5,
    Num6,
    Num7,
    Num8,
    Num9,

    Space,
    Return,
    Escape,
    Backspace,
    Tab,
    Delete,
    Insert,
    Home,
    End,
    PageUp,
    PageDown,
    Up,
    Down,
    Left,
    Right,
    LeftShift,
    RightShift,
    LeftControl,
    RightControl,
    LeftAlt,
    RightAlt,

    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,

    Keypad0,
    Keypad1,
    Keypad2,
    Keypad3,
    Keypad4,
    Keypad5,
    Keypad6,
    Keypad7,
    Keypad8,
    Keypad9,
    KeypadEnter,

    Count
};

enum class EMouseButton : std::uint8_t
{
    Left,
    Middle,
    Right,

    Count
};

/// Gamepad axes, normalised by the adapter: sticks in [-1, 1] with +Y meaning pushed
/// up/forward, triggers in [0, 1].
enum class EGamepadAxis : std::uint8_t
{
    LeftX,
    LeftY,
    RightX,
    RightY,
    LeftTrigger,
    RightTrigger,

    Count
};

/// Gamepad buttons by position, so they work for any controller layout.
enum class EGamepadButton : std::uint8_t
{
    South, ///< A on Xbox, Cross on PlayStation
    East,  ///< B / Circle
    West,  ///< X / Square
    North, ///< Y / Triangle
    Back,
    Guide,
    Start,
    LeftStick,
    RightStick,
    LeftShoulder,
    RightShoulder,
    DPadUp,
    DPadDown,
    DPadLeft,
    DPadRight,

    Count
};

} // namespace rtc
