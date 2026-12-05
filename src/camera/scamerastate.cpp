#include "camera/scamerastate.h"

#include <array>

namespace rtc {

//------------------------------------------------------------------------------------------
SCameraState SCameraState::lookAt(Vector3 const& eye, Vector3 const& target, Angle const fovY)
{
    SCameraState state;
    state.position    = eye;
    state.orientation = math::lookRotation(target - eye);
    state.fovY        = fovY;
    state.focusPoint  = target;
    return state;
}
//------------------------------------------------------------------------------------------
char const* toString(EInterpolation const interpolation)
{
    switch (interpolation)
    {
        case EInterpolation::Linear:     return "Linear";
        case EInterpolation::FocusOrbit: return "Orbit focus";
    }
    return "Unknown";
}
//------------------------------------------------------------------------------------------
std::span<EInterpolation const> allInterpolations()
{
    static constexpr std::array kInterpolations{EInterpolation::Linear, EInterpolation::FocusOrbit};
    return kInterpolations;
}
//------------------------------------------------------------------------------------------
namespace {

SCameraState blendLinear(SCameraState const& from, SCameraState const& to, float const t)
{
    SCameraState result;
    result.position    = math::lerp(from.position, to.position, t);
    result.orientation = Quaternion::Slerp(t, from.orientation, to.orientation, true);
    result.orientation.normalise();
    result.fovY = Angle::radians(math::lerp(from.fovY.valueRadians(), to.fovY.valueRadians(), t));
    if (from.focusPoint && to.focusPoint)
    {
        result.focusPoint = math::lerp(*from.focusPoint, *to.focusPoint, t);
    }
    else
    {
        result.focusPoint = t < 0.5f ? from.focusPoint : to.focusPoint;
    }
    return result;
}

} // namespace
//------------------------------------------------------------------------------------------
SCameraState blendCameraStates(SCameraState const& from, SCameraState const& to, float const t,
                               EInterpolation const interpolation)
{
    // Note: t may exceed 1 for overshooting easings (EaseOutBack); both paths extrapolate.
    if (t == 0.0f)
    {
        return from;
    }

    bool const canOrbit = interpolation == EInterpolation::FocusOrbit && from.focusPoint && to.focusPoint;
    if (!canOrbit)
    {
        return blendLinear(from, to, t);
    }

    Vector3 const fromOffset   = from.position - *from.focusPoint;
    Vector3 const toOffset     = to.position - *to.focusPoint;
    float const   fromDistance = fromOffset.length();
    float const   toDistance   = toOffset.length();
    if (fromDistance < 1e-3f || toDistance < 1e-3f)
    {
        return blendLinear(from, to, t);
    }

    // Move the focus point linearly, and the camera around it on a sphere whose radius blends
    // between the two camera distances. The camera never passes through the subject.
    SCameraState  result;
    Vector3 const focus    = math::lerp(*from.focusPoint, *to.focusPoint, t);
    float const   distance = math::lerp(fromDistance, toDistance, t);
    result.position        = focus + math::slerpDirection(fromOffset, toOffset, t) * distance;
    result.focusPoint      = focus;
    result.fovY            = Angle::radians(math::lerp(from.fovY.valueRadians(), to.fovY.valueRadians(), t));

    // Each camera may not look exactly at its focus point (look-ahead, shoulder offsets,
    // framing). Blend that residual rotation separately so framing changes smoothly too.
    Quaternion const fromAim      = math::lookRotation(*from.focusPoint - from.position);
    Quaternion const toAim        = math::lookRotation(*to.focusPoint - to.position);
    Quaternion const fromResidual = fromAim.Inverse() * from.orientation;
    Quaternion const toResidual   = toAim.Inverse() * to.orientation;
    Quaternion       residual     = Quaternion::Slerp(t, fromResidual, toResidual, true);
    residual.normalise();

    result.orientation = math::lookRotation(focus - result.position) * residual;
    result.orientation.normalise();
    return result;
}

} // namespace rtc
