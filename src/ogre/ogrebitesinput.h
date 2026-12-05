#pragma once

// Translates OgreBites (SDL2) input events into the camera system's engine-neutral input
// codes. This and CRtcApplication's event handlers are the whole input port for OGRE.

#include "input/inputcodes.h"

#include <OgreInput.h>

#include <optional>

namespace rtc {

class CInputManager;

[[nodiscard]] EKey                          fromOgreBitesKey(OgreBites::Keycode key);
[[nodiscard]] std::optional<EMouseButton>   fromOgreBitesMouseButton(unsigned char button);
[[nodiscard]] std::optional<EGamepadAxis>   fromOgreBitesAxis(unsigned char axis);
[[nodiscard]] std::optional<EGamepadButton> fromOgreBitesButton(unsigned char button);

/// Normalises an SDL axis value to the camera system's convention (sticks in [-1, 1] with
/// +Y meaning up, triggers in [0, 1]).
[[nodiscard]] float normaliseOgreBitesAxis(EGamepadAxis axis, short value);

/// Forwards one event to @p input.
void forwardKey(OgreBites::KeyboardEvent const& event, bool down, CInputManager& input);
void forwardMouseMotion(OgreBites::MouseMotionEvent const& event, CInputManager& input);
void forwardMouseButton(OgreBites::MouseButtonEvent const& event, bool down, CInputManager& input);
void forwardMouseWheel(OgreBites::MouseWheelEvent const& event, CInputManager& input);
void forwardGamepadAxis(OgreBites::AxisEvent const& event, CInputManager& input);
void forwardGamepadButton(OgreBites::ButtonEvent const& event, bool down, CInputManager& input);

} // namespace rtc
