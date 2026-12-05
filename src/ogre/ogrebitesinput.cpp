#include "ogre/ogrebitesinput.h"

#include "input/cinputmanager.h"

#include <algorithm>

namespace rtc {

namespace {

/// SDL2 keycodes for keys without a printable character are scancodes with bit 30 set.
constexpr OgreBites::Keycode scancodeKey(int const scancode)
{
    return scancode | (1 << 30);
}

template <typename TEnum>
constexpr TEnum offset(TEnum const first, int const by)
{
    return static_cast<TEnum>(static_cast<int>(first) + by);
}

} // namespace
//------------------------------------------------------------------------------------------
EKey fromOgreBitesKey(OgreBites::Keycode const key)
{
    if (key >= 'a' && key <= 'z')
    {
        return offset(EKey::A, key - 'a');
    }
    if (key >= '0' && key <= '9')
    {
        return offset(EKey::Num0, key - '0');
    }
    if (key >= scancodeKey(0x3A) && key <= scancodeKey(0x45))
    {
        return offset(EKey::F1, key - scancodeKey(0x3A));
    }
    if (key >= scancodeKey(0x59) && key <= scancodeKey(0x61))
    {
        return offset(EKey::Keypad1, key - scancodeKey(0x59));
    }

    switch (key)
    {
        case ' ':                return EKey::Space;
        case '\r':               return EKey::Return;
        case 27:                 return EKey::Escape;
        case '\b':               return EKey::Backspace;
        case '\t':               return EKey::Tab;
        case 127:                return EKey::Delete;
        case scancodeKey(0x49):  return EKey::Insert;
        case scancodeKey(0x4A):  return EKey::Home;
        case scancodeKey(0x4B):  return EKey::PageUp;
        case scancodeKey(0x4D):  return EKey::End;
        case scancodeKey(0x4E):  return EKey::PageDown;
        case scancodeKey(0x4F):  return EKey::Right;
        case scancodeKey(0x50):  return EKey::Left;
        case scancodeKey(0x51):  return EKey::Down;
        case scancodeKey(0x52):  return EKey::Up;
        case scancodeKey(0x58):  return EKey::KeypadEnter;
        case scancodeKey(0x62):  return EKey::Keypad0;
        case scancodeKey(0xE0):  return EKey::LeftControl;
        case scancodeKey(0xE1):  return EKey::LeftShift;
        case scancodeKey(0xE2):  return EKey::LeftAlt;
        case scancodeKey(0xE4):  return EKey::RightControl;
        case scancodeKey(0xE5):  return EKey::RightShift;
        case scancodeKey(0xE6):  return EKey::RightAlt;
        default:                 return EKey::Unknown;
    }
}
//------------------------------------------------------------------------------------------
std::optional<EMouseButton> fromOgreBitesMouseButton(unsigned char const button)
{
    switch (button)
    {
        case OgreBites::BUTTON_LEFT:   return EMouseButton::Left;
        case OgreBites::BUTTON_MIDDLE: return EMouseButton::Middle;
        case OgreBites::BUTTON_RIGHT:  return EMouseButton::Right;
        default:                       return std::nullopt;
    }
}
//------------------------------------------------------------------------------------------
std::optional<EGamepadAxis> fromOgreBitesAxis(unsigned char const axis)
{
    // SDL_GameControllerAxis uses the same order as EGamepadAxis.
    if (axis < static_cast<unsigned char>(EGamepadAxis::Count))
    {
        return static_cast<EGamepadAxis>(axis);
    }
    return std::nullopt;
}
//------------------------------------------------------------------------------------------
std::optional<EGamepadButton> fromOgreBitesButton(unsigned char const button)
{
    // SDL_GameControllerButton uses the same order as EGamepadButton (A = South, ...).
    if (button < static_cast<unsigned char>(EGamepadButton::Count))
    {
        return static_cast<EGamepadButton>(button);
    }
    return std::nullopt;
}
//------------------------------------------------------------------------------------------
float normaliseOgreBitesAxis(EGamepadAxis const axis, short const value)
{
    float const normalised = std::clamp(static_cast<float>(value) / 32767.0f, -1.0f, 1.0f);
    // SDL reports stick Y as positive when pushed down.
    return (axis == EGamepadAxis::LeftY || axis == EGamepadAxis::RightY) ? -normalised : normalised;
}
//------------------------------------------------------------------------------------------
void forwardKey(OgreBites::KeyboardEvent const& event, bool const down, CInputManager& input)
{
    EKey const key = fromOgreBitesKey(event.keysym.sym);
    if (down)
    {
        input.keyDown(key);
    }
    else
    {
        input.keyUp(key);
    }
}
//------------------------------------------------------------------------------------------
void forwardMouseMotion(OgreBites::MouseMotionEvent const& event, CInputManager& input)
{
    input.mouseMoved(event.x, event.y, event.xrel, event.yrel);
}
//------------------------------------------------------------------------------------------
void forwardMouseButton(OgreBites::MouseButtonEvent const& event, bool const down, CInputManager& input)
{
    if (auto const button = fromOgreBitesMouseButton(event.button))
    {
        input.mouseButton(*button, down);
    }
}
//------------------------------------------------------------------------------------------
void forwardMouseWheel(OgreBites::MouseWheelEvent const& event, CInputManager& input)
{
    input.mouseWheel(static_cast<float>(event.y));
}
//------------------------------------------------------------------------------------------
void forwardGamepadAxis(OgreBites::AxisEvent const& event, CInputManager& input)
{
    if (auto const axis = fromOgreBitesAxis(event.axis))
    {
        input.gamepadAxis(*axis, normaliseOgreBitesAxis(*axis, event.value));
    }
}
//------------------------------------------------------------------------------------------
void forwardGamepadButton(OgreBites::ButtonEvent const& event, bool const down, CInputManager& input)
{
    if (auto const button = fromOgreBitesButton(event.button))
    {
        input.gamepadButton(*button, down);
    }
}

} // namespace rtc
