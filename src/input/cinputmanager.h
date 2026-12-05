#pragma once

#include "input/ccontrolmanager.h"
#include "input/inputcodes.h"

#include <array>
#include <cstddef>
#include <vector>

namespace rtc {

/// Turns raw device input into the logical controller state in CControlManager, which is
/// all that game and camera code reads.
///
/// It knows nothing about any windowing or input library: an adapter feeds it events using
/// the engine-neutral codes in input/inputcodes.h. Events arrive whenever the platform
/// delivers them; update() folds them into one consistent snapshot per frame, including
/// pressed/released edges.
class CInputManager
{
public:
    CInputManager();

    CInputManager(CInputManager const&)            = delete;
    CInputManager& operator=(CInputManager const&) = delete;

    // --- Events (from an engine adapter) -------------------------------------------------
    void keyDown(EKey key);
    void keyUp(EKey key);
    /// Absolute pointer position and movement since the previous event, in pixels.
    void mouseMoved(int x, int y, int deltaX, int deltaY);
    void mouseButton(EMouseButton button, bool down);
    /// Wheel notches; positive is away from the user.
    void mouseWheel(float notches);
    void gamepadAxis(EGamepadAxis axis, float value);
    void gamepadButton(EGamepadButton button, bool down);
    /// Forget held keys and buttons (e.g. the window lost focus, so releases won't arrive).
    void releaseAll();

    /// Builds this frame's controller data. Call once per frame, before game logic.
    void update(float deltaTime);

    // --- Bindings ------------------------------------------------------------------------
    void bindKey(EKey key, EButton button);
    void unbindKey(EKey key);
    void clearKeyBindings();
    void bindGamepadButton(EGamepadButton gamepadButton, EButton button);
    void clearGamepadBindings();

    /// Stick dead zone (radial, rescaled so full deflection is still 1).
    void setDeadZone(float const deadZone) { mDeadZone = deadZone; }

    // --- Queries -------------------------------------------------------------------------
    [[nodiscard]] bool isKeyDown(EKey key) const { return mKeysDown[index(key)]; }
    /// True if @p key went down since the previous frame.
    [[nodiscard]] bool wasKeyPressed(EKey key) const { return mKeysPressedThisFrame[index(key)]; }
    [[nodiscard]] bool isMouseButtonDown(EMouseButton button) const { return mMouseButtons[index(button)]; }

    /// While captured, all mouse movement turns the camera (no need to hold the right button).
    void               setMouseCaptured(bool const captured) { mMouseCaptured = captured; }
    [[nodiscard]] bool isMouseCaptured() const { return mMouseCaptured; }

    [[nodiscard]] CControlManager&       getControlManager() { return mControlManager; }
    [[nodiscard]] CControlManager const& getControlManager() const { return mControlManager; }

    /// The keyboard/mouse/first-gamepad player.
    [[nodiscard]] SControllerData const& getPrimaryController() const
    {
        return mControlManager.getControllerData(CControlManager::kControllerId_0);
    }

private:
    template <typename TEnum>
    static constexpr std::size_t index(TEnum const value)
    {
        return static_cast<std::size_t>(value);
    }

    struct SKeyBinding
    {
        EKey    key;
        EButton button;
    };
    struct SGamepadBinding
    {
        EGamepadButton gamepadButton;
        EButton        button;
    };

    CControlManager mControlManager;

    std::vector<SKeyBinding>     mKeyBindings;
    std::vector<SGamepadBinding> mGamepadBindings;

    static constexpr std::size_t kKeyCount = static_cast<std::size_t>(EKey::Count);
    std::array<bool, kKeyCount>  mKeysDown{};
    std::array<bool, kKeyCount>  mKeysPressedPending{};
    std::array<bool, kKeyCount>  mKeysPressedThisFrame{};

    std::array<bool, static_cast<std::size_t>(EMouseButton::Count)> mMouseButtons{};
    int                                                             mMouseX           = 0;
    int                                                             mMouseY           = 0;
    int                                                             mPendingRelativeX = 0;
    int                                                             mPendingRelativeY = 0;
    float                                                           mPendingWheel     = 0.0f;
    bool                                                            mMouseCaptured    = false;

    std::array<float, static_cast<std::size_t>(EGamepadAxis::Count)>  mGamepadAxes{};
    std::array<bool, static_cast<std::size_t>(EGamepadButton::Count)> mGamepadButtons{};
    float                                                             mDeadZone = 0.2f;
};

} // namespace rtc
