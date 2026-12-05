#pragma once

#include "math/rtc_math.h"

#include "math/angle.h"
#include "math/quaternion.h"
#include "math/vector3.h"

#include <optional>
#include <span>

namespace rtc {

/// Everything a camera behaviour produces each frame. Viewports blend these during
/// transitions and layer camera shake on top; an engine adapter applies the result to the
/// engine's camera.
struct SCameraState
{
    Vector3    position    = Vector3::ZERO;
    Quaternion orientation = Quaternion::IDENTITY;
    Angle      fovY        = Angle::degrees(60.0f);

    /// The point the camera is framing, when it has one (a player, a look-at target...).
    /// Transitions between two cameras with focus points orbit around the subject instead of
    /// cutting straight through it.
    std::optional<Vector3> focusPoint;

    [[nodiscard]] Vector3 forward() const { return orientation * Vector3::NEGATIVE_UNIT_Z; }
    [[nodiscard]] Vector3 right() const { return orientation * Vector3::UNIT_X; }
    [[nodiscard]] Vector3 up() const { return orientation * Vector3::UNIT_Y; }

    /// Camera at @p eye looking at @p target. The target becomes the focus point.
    [[nodiscard]] static SCameraState lookAt(Vector3 const& eye, Vector3 const& target,
                                             Angle fovY = Angle::degrees(60.0f));
};

/// How positions move during a transition between two cameras.
enum class EInterpolation
{
    /// Straight-line position, spherical orientation.
    Linear,
    /// Orbit around the blended focus points, keeping the subject framed throughout.
    /// Falls back to Linear when either camera has no focus point.
    FocusOrbit,
};

char const*                     toString(EInterpolation interpolation);
std::span<EInterpolation const> allInterpolations();

/// Describes how a viewport moves from one camera to another.
struct STransition
{
    float          duration      = 0.0f; ///< Seconds. 0 is a cut.
    math::EEasing  easing        = math::EEasing::SmoothStep;
    EInterpolation interpolation = EInterpolation::FocusOrbit;

    [[nodiscard]] bool isCut() const { return duration <= 0.0f; }

    [[nodiscard]] static STransition cut() { return {}; }
    [[nodiscard]] static STransition blend(float const seconds, math::EEasing const easing = math::EEasing::SmoothStep,
                                           EInterpolation const interpolation = EInterpolation::FocusOrbit)
    {
        return {seconds, easing, interpolation};
    }
};

/// Interpolates between two camera states; @p t is already eased.
[[nodiscard]] SCameraState blendCameraStates(SCameraState const& from, SCameraState const& to, float t,
                                             EInterpolation interpolation = EInterpolation::FocusOrbit);

} // namespace rtc
