#include "input/cinputmanager.h"

#include <algorithm>
#include <cmath>

namespace rtc {

namespace {

/// Radial dead zone with rescaling, so small stick drift is ignored but full range remains.
SStick applyDeadZone(float const x, float const y, float const deadZone)
{
    float const length = std::sqrt(x * x + y * y);
    if (length <= deadZone)
    {
        return {};
    }
    float const scaled = std::min(1.0f, (length - deadZone) / (1.0f - deadZone));
    return {x / length * scaled, y / length * scaled};
}

} // namespace
//------------------------------------------------------------------------------------------
CInputManager::CInputManager()
{
    // The original sample's keyboard map, plus WASD and the newer logical buttons.
    // Like the original comment said, this could be loaded from a file.
    bindKey(EKey::Up, kButton_Up);
    bindKey(EKey::Down, kButton_Down);
    bindKey(EKey::Left, kButton_Left);
    bindKey(EKey::Right, kButton_Right);
    bindKey(EKey::W, kButton_Up);
    bindKey(EKey::S, kButton_Down);
    bindKey(EKey::A, kButton_Left);
    bindKey(EKey::D, kButton_Right);
    bindKey(EKey::Keypad8, kButton_Up);
    bindKey(EKey::Keypad2, kButton_Down);
    bindKey(EKey::Keypad4, kButton_Left);
    bindKey(EKey::Keypad6, kButton_Right);

    bindKey(EKey::Return, kButton_Start);
    bindKey(EKey::Backspace, kButton_Back);
    bindKey(EKey::Space, kButton_Jump);
    bindKey(EKey::F, kButton_Action);
    bindKey(EKey::LeftShift, kButton_Boost);
    bindKey(EKey::PageUp, kButton_Rise);
    bindKey(EKey::PageDown, kButton_Fall);
    bindKey(EKey::Escape, kButton_ApplicationQuit);

    bindGamepadButton(EGamepadButton::South, kButton_Jump);
    bindGamepadButton(EGamepadButton::East, kButton_Action);
    bindGamepadButton(EGamepadButton::Back, kButton_Back);
    bindGamepadButton(EGamepadButton::Start, kButton_Start);
    bindGamepadButton(EGamepadButton::LeftStick, kButton_Boost);
    bindGamepadButton(EGamepadButton::LeftShoulder, kButton_Fall);
    bindGamepadButton(EGamepadButton::RightShoulder, kButton_Rise);
    bindGamepadButton(EGamepadButton::DPadUp, kButton_Up);
    bindGamepadButton(EGamepadButton::DPadDown, kButton_Down);
    bindGamepadButton(EGamepadButton::DPadLeft, kButton_Left);
    bindGamepadButton(EGamepadButton::DPadRight, kButton_Right);
}
//------------------------------------------------------------------------------------------
void CInputManager::bindKey(EKey const key, EButton const button)
{
    mKeyBindings.push_back({key, button});
}
//------------------------------------------------------------------------------------------
void CInputManager::unbindKey(EKey const key)
{
    std::erase_if(mKeyBindings, [key](SKeyBinding const& binding) { return binding.key == key; });
}
//------------------------------------------------------------------------------------------
void CInputManager::clearKeyBindings()
{
    mKeyBindings.clear();
}
//------------------------------------------------------------------------------------------
void CInputManager::bindGamepadButton(EGamepadButton const gamepadButton, EButton const button)
{
    mGamepadBindings.push_back({gamepadButton, button});
}
//------------------------------------------------------------------------------------------
void CInputManager::clearGamepadBindings()
{
    mGamepadBindings.clear();
}
//------------------------------------------------------------------------------------------
void CInputManager::keyDown(EKey const key)
{
    if (key == EKey::Unknown || key == EKey::Count)
    {
        return;
    }
    if (!mKeysDown[index(key)])
    {
        mKeysPressedPending[index(key)] = true;
    }
    mKeysDown[index(key)] = true;
}
//------------------------------------------------------------------------------------------
void CInputManager::keyUp(EKey const key)
{
    if (key != EKey::Count)
    {
        mKeysDown[index(key)] = false;
    }
}
//------------------------------------------------------------------------------------------
void CInputManager::mouseMoved(int const x, int const y, int const deltaX, int const deltaY)
{
    mMouseX = x;
    mMouseY = y;
    mPendingRelativeX += deltaX;
    mPendingRelativeY += deltaY;
}
//------------------------------------------------------------------------------------------
void CInputManager::mouseButton(EMouseButton const button, bool const down)
{
    if (button != EMouseButton::Count)
    {
        mMouseButtons[index(button)] = down;
    }
}
//------------------------------------------------------------------------------------------
void CInputManager::mouseWheel(float const notches)
{
    mPendingWheel += notches;
}
//------------------------------------------------------------------------------------------
void CInputManager::gamepadAxis(EGamepadAxis const axis, float const value)
{
    if (axis != EGamepadAxis::Count)
    {
        mGamepadAxes[index(axis)] = std::clamp(value, -1.0f, 1.0f);
    }
}
//------------------------------------------------------------------------------------------
void CInputManager::gamepadButton(EGamepadButton const button, bool const down)
{
    if (button != EGamepadButton::Count)
    {
        mGamepadButtons[index(button)] = down;
    }
}
//------------------------------------------------------------------------------------------
void CInputManager::releaseAll()
{
    mKeysDown.fill(false);
    mMouseButtons.fill(false);
    mGamepadButtons.fill(false);
    mGamepadAxes.fill(0.0f);
}
//------------------------------------------------------------------------------------------
void CInputManager::update(float const deltaTime)
{
    mKeysPressedThisFrame = mKeysPressedPending;
    mKeysPressedPending.fill(false);

    SControllerData&    controller  = mControlManager.getControllerData(CControlManager::kControllerId_0);
    std::uint32_t const lastButtons = controller.buttons;
    std::uint32_t       buttons     = 0;

    for (SKeyBinding const& binding : mKeyBindings)
    {
        if (mKeysDown[index(binding.key)])
        {
            buttons |= binding.button;
        }
    }
    for (SGamepadBinding const& binding : mGamepadBindings)
    {
        if (mGamepadButtons[index(binding.gamepadButton)])
        {
            buttons |= binding.button;
        }
    }

    bool const looking = mMouseCaptured || isMouseButtonDown(EMouseButton::Right);
    if (looking)
    {
        buttons |= kButton_Look;
    }

    controller.pointerX.absolute = mMouseX;
    controller.pointerY.absolute = mMouseY;
    controller.pointerX.relative = looking ? mPendingRelativeX : 0;
    controller.pointerY.relative = looking ? mPendingRelativeY : 0;
    mPendingRelativeX            = 0;
    mPendingRelativeY            = 0;

    // Movement: digital directions, unless the stick is pushed further.
    SStick digital;
    digital.x = ((buttons & kButton_Right) ? 1.0f : 0.0f) - ((buttons & kButton_Left) ? 1.0f : 0.0f);
    digital.y = ((buttons & kButton_Up) ? 1.0f : 0.0f) - ((buttons & kButton_Down) ? 1.0f : 0.0f);
    if (digital.lengthSquared() > 1.0f)
    {
        float const inverseLength = 1.0f / std::sqrt(digital.lengthSquared());
        digital.x *= inverseLength;
        digital.y *= inverseLength;
    }
    auto         axis       = [this](EGamepadAxis const a) { return mGamepadAxes[index(a)]; };
    SStick const leftStick  = applyDeadZone(axis(EGamepadAxis::LeftX), axis(EGamepadAxis::LeftY), mDeadZone);
    SStick const rightStick = applyDeadZone(axis(EGamepadAxis::RightX), axis(EGamepadAxis::RightY), mDeadZone);
    controller.moveStick    = leftStick.lengthSquared() > digital.lengthSquared() ? leftStick : digital;
    controller.lookStick    = rightStick;

    float const triggers =
        std::max(0.0f, axis(EGamepadAxis::RightTrigger)) - std::max(0.0f, axis(EGamepadAxis::LeftTrigger));
    controller.zoom = mPendingWheel + triggers * 8.0f * deltaTime;
    mPendingWheel   = 0.0f;

    controller.buttons     = buttons;
    controller.buttonsDown = BUTTONS_DOWN(lastButtons, buttons);
    controller.buttonsUp   = BUTTONS_UP(lastButtons, buttons);
}

} // namespace rtc
