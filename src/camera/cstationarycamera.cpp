#include "camera/cstationarycamera.h"

#include "debug/idebugdraw.h"
#include "game/cactor.h"
#include "math/rtc_math.h"

#include <algorithm>
#include <cmath>

namespace rtc {

//------------------------------------------------------------------------------------------
CStationaryCamera::CStationaryCamera(TCameraId const cameraId, std::string name)
    : CGameCamera(cameraId, std::move(name), kType)
{
}
//------------------------------------------------------------------------------------------
Vector3 CStationaryCamera::lookTarget() const
{
    return mTarget ? mTarget->getPosition() + Vector3(0.0f, mTargetHeight, 0.0f) : mLookAtPoint;
}
//------------------------------------------------------------------------------------------
void CStationaryCamera::onActivate(SCameraState const& /*previous*/)
{
    aim(0.0f, true);
}
//------------------------------------------------------------------------------------------
void CStationaryCamera::update(SControllerData const& /*input*/, float const deltaTime)
{
    aim(deltaTime, false);
}
//------------------------------------------------------------------------------------------
void CStationaryCamera::aim(float const deltaTime, bool const snap)
{
    Vector3 const    look    = lookTarget();
    Quaternion const desired = math::lookRotation(look - mState.position);
    mState.orientation       = (snap || mOrientationDamping <= 0.0f)
                                   ? desired
                                   : math::damp(mState.orientation, desired, mOrientationDamping, deltaTime);
    mState.focusPoint        = look;

    if (mAutoZoom && mTarget)
    {
        float const distance = std::max(0.1f, mState.position.distance(look));
        float const fov      = 2.0f * std::atan(0.5f * mFramingHeight / distance);
        float const clamped  = std::clamp(fov, mMinFov.valueRadians(), mMaxFov.valueRadians());
        mState.fovY =
            Angle::radians(snap ? clamped : math::damp(mState.fovY.valueRadians(), clamped, mZoomDamping, deltaTime));
    }
}
//------------------------------------------------------------------------------------------
void CStationaryCamera::drawDebug(IDebugDraw& draw) const
{
    ColourValue const colour(0.4f, 0.8f, 1.0f);
    Vector3 const     half(0.3f);
    draw.box(AxisAlignedBox(mState.position - half, mState.position + half), colour);
    draw.arrow(mState.position, mState.position + mState.forward() * 2.0f, colour);
    draw.line(mState.position, lookTarget(), colour * 0.6f);
}

} // namespace rtc
