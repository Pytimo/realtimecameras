#include "camera/corbitcamera.h"

#include "debug/idebugdraw.h"
#include "game/cactor.h"
#include "input/scontrollerdata.h"
#include "math/rtc_math.h"

#include <algorithm>
#include <cmath>

namespace rtc {

//------------------------------------------------------------------------------------------
COrbitCamera::COrbitCamera(TCameraId const cameraId, std::string name)
    : CGameCamera(cameraId, std::move(name), kType)
{
    setOrbit(Angle::radians(0.0f), mSettings.elevation, mSettings.distance);
}
//------------------------------------------------------------------------------------------
void COrbitCamera::setFocusPoint(Vector3 const& focus)
{
    mFixedFocus = focus;
    if (!mTarget)
    {
        mFocus         = focus;
        mFocusVelocity = Vector3::ZERO;
        rebuildState();
    }
}
//------------------------------------------------------------------------------------------
void COrbitCamera::setOrbit(Angle const azimuth, Angle const elevation, float const distance)
{
    mAzimuth = mAzimuthTarget = math::wrapAngle(azimuth.valueRadians());
    mElevation = mElevationTarget = std::clamp(elevation.valueRadians(), mSettings.minElevation.valueRadians(),
                                               mSettings.maxElevation.valueRadians());
    mDistance = mDistanceTarget = std::clamp(distance, mSettings.minDistance, mSettings.maxDistance);
    rebuildState();
}
//------------------------------------------------------------------------------------------
Vector3 COrbitCamera::desiredFocus() const
{
    return mTarget ? mTarget->getPosition() + mSettings.focusOffset : mFixedFocus;
}
//------------------------------------------------------------------------------------------
void COrbitCamera::rebuildState()
{
    mState.position    = mFocus + math::sphericalOffset(mAzimuth, mElevation, mDistance);
    mState.orientation = math::lookRotation(mFocus - mState.position);
    mState.focusPoint  = mFocus;
}
//------------------------------------------------------------------------------------------
void COrbitCamera::update(SControllerData const& input, float const deltaTime)
{
    if (!mInitialised)
    {
        mFocus       = desiredFocus();
        mInitialised = true;
    }

    if (mSettings.userControl)
    {
        float const mouse = mSettings.mouseSensitivity.valueRadians();
        float const stick = mSettings.stickLookRate.valueRadians() * deltaTime;
        mAzimuthTarget -= static_cast<float>(input.pointerX.relative) * mouse + input.lookStick.x * stick;
        mElevationTarget += static_cast<float>(input.pointerY.relative) * mouse - input.lookStick.y * stick;
        mDistanceTarget -= input.zoom * mSettings.zoomStep;
    }
    mAzimuthTarget = math::wrapAngle(mAzimuthTarget + mSettings.autoRotateSpeed.valueRadians() * deltaTime);
    mElevationTarget =
        std::clamp(mElevationTarget, mSettings.minElevation.valueRadians(), mSettings.maxElevation.valueRadians());
    mDistanceTarget = std::clamp(mDistanceTarget, mSettings.minDistance, mSettings.maxDistance);

    mAzimuth   = math::dampAngle(mAzimuth, mAzimuthTarget, mSettings.angleDampRate, deltaTime);
    mElevation = math::damp(mElevation, mElevationTarget, mSettings.angleDampRate, deltaTime);
    mDistance  = math::damp(mDistance, mDistanceTarget, mSettings.angleDampRate, deltaTime);
    mFocus     = math::smoothDamp(mFocus, desiredFocus(), mFocusVelocity, mSettings.focusSmoothTime, deltaTime);

    rebuildState();
}
//------------------------------------------------------------------------------------------
void COrbitCamera::drawDebug(IDebugDraw& draw) const
{
    ColourValue const colour(0.75f, 0.5f, 1.0f);
    draw.cross(mFocus, 0.6f, colour);
    float const horizontalRadius = std::cos(mElevation) * mDistance;
    float const height           = std::sin(mElevation) * mDistance;
    draw.circle(mFocus + Vector3(0.0f, height, 0.0f), Vector3::UNIT_Y, horizontalRadius, colour, 48);
    draw.line(mFocus, mState.position, colour);
}

} // namespace rtc
