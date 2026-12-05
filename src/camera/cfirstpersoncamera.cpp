#include "camera/cfirstpersoncamera.h"

#include "input/scontrollerdata.h"
#include "math/rtc_math.h"

#include <algorithm>

namespace rtc {

//------------------------------------------------------------------------------------------
CFirstPersonCamera::CFirstPersonCamera(TCameraId const cameraId, std::string name)
    : CGameCamera(cameraId, std::move(name), kType)
{
    // The original sample's starting pose: above the ground, back from the origin, facing -Z.
    mState.position = Vector3(0.0f, 50.0f, 500.0f);
    rebuildOrientation();
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::setPosition(Vector3 const& position)
{
    mState.position = position;
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::lookAt(Vector3 const& target)
{
    Vector3 const direction = target - mState.position;
    if (direction.squaredLength() > 1e-8f)
    {
        math::forwardToYawPitch(direction, mYaw, mPitch);
        rebuildOrientation();
    }
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::setYawPitch(Angle const yaw, Angle const pitch)
{
    mYaw   = yaw.valueRadians();
    mPitch = pitch.valueRadians();
    rebuildOrientation();
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::rebuildOrientation()
{
    float const limit  = mPitchLimit.valueRadians();
    mPitch             = std::clamp(mPitch, -limit, limit);
    mYaw               = math::wrapAngle(mYaw);
    mState.orientation = math::yawPitchToOrientation(mYaw, mPitch);
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::onActivate(SCameraState const& previous)
{
    mVelocity = Vector3::ZERO;
    if (mInheritOnActivate)
    {
        mState.position = previous.position;
        mState.fovY     = previous.fovY;
        math::forwardToYawPitch(previous.forward(), mYaw, mPitch);
        rebuildOrientation();
    }
}
//------------------------------------------------------------------------------------------
void CFirstPersonCamera::update(SControllerData const& input, float const deltaTime)
{
    // Mouse deltas are already "per frame", so they are not scaled by time; stick input is a rate.
    float const mouseScale = mMouseSensitivity.valueRadians();
    float const stickScale = mStickLookRate.valueRadians() * deltaTime;
    mYaw -= static_cast<float>(input.pointerX.relative) * mouseScale + input.lookStick.x * stickScale;
    mPitch -= static_cast<float>(input.pointerY.relative) * mouseScale - input.lookStick.y * stickScale;
    rebuildOrientation();

    float vertical = 0.0f;
    if (input.isHeld(kButton_Rise))
    {
        vertical += 1.0f;
    }
    if (input.isHeld(kButton_Fall))
    {
        vertical -= 1.0f;
    }

    Vector3 direction =
        mState.forward() * input.moveStick.y + mState.right() * input.moveStick.x + Vector3::UNIT_Y * vertical;
    if (direction.squaredLength() > 1.0f)
    {
        direction.normalise();
    }

    float const speed = mMoveSpeed * (input.isHeld(kButton_Boost) ? mBoostMultiplier : 1.0f);
    mVelocity         = math::damp(mVelocity, direction * speed, 12.0f, deltaTime);
    mState.position += mVelocity * deltaTime;
    mState.focusPoint.reset();
}

} // namespace rtc
