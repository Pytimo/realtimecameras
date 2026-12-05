#include "camera/csplinecamera.h"

#include "debug/idebugdraw.h"
#include "game/cactor.h"
#include "math/rtc_math.h"

#include <algorithm>
#include <cmath>

namespace rtc {

//------------------------------------------------------------------------------------------
CSplineCamera::CSplineCamera(TCameraId const cameraId, std::string name)
    : CGameCamera(cameraId, std::move(name), kType)
{
}
//------------------------------------------------------------------------------------------
void CSplineCamera::setPath(CCatmullRomSpline path)
{
    mPath        = std::move(path);
    mInitialised = false;
}
//------------------------------------------------------------------------------------------
void CSplineCamera::restart()
{
    mTime        = 0.0f;
    mFinished    = false;
    mInitialised = false;
}
//------------------------------------------------------------------------------------------
float CSplineCamera::getProgress() const
{
    return mDuration > 0.0f ? math::clamp01(mTime / mDuration) : 1.0f;
}
//------------------------------------------------------------------------------------------
float CSplineCamera::trackedDistance() const
{
    if (!mTarget)
    {
        return mDistanceAlongPath;
    }
    return mPath.closestDistance(mTarget->getPosition()) + mTrackLead;
}
//------------------------------------------------------------------------------------------
void CSplineCamera::onActivate(SCameraState const& /*previous*/)
{
    if (mMode == EMode::Track && mPath.isValid())
    {
        place(0.0f, true);
    }
}
//------------------------------------------------------------------------------------------
void CSplineCamera::update(SControllerData const& /*input*/, float const deltaTime)
{
    if (!mPath.isValid())
    {
        return;
    }

    if (mMode == EMode::Timed)
    {
        mTime += deltaTime;
        if (mLooping && mDuration > 0.0f)
        {
            mTime = std::fmod(mTime, mDuration);
        }
        mFinished = !mLooping && mTime >= mDuration;
    }
    place(deltaTime, !mInitialised);
}
//------------------------------------------------------------------------------------------
void CSplineCamera::place(float const deltaTime, bool const snap)
{
    float const length = mPath.getLength();
    switch (mMode)
    {
        case EMode::Track:
        {
            float const desired = std::clamp(trackedDistance(), 0.0f, length);
            if (snap)
            {
                mDistanceAlongPath         = desired;
                mDistanceAlongPathVelocity = 0.0f;
            }
            else
            {
                mDistanceAlongPath = math::smoothDamp(mDistanceAlongPath, desired, mDistanceAlongPathVelocity,
                                                      mTrackSmoothTime, deltaTime);
            }
            break;
        }
        case EMode::Timed: mDistanceAlongPath = length * math::ease(mEasing, getProgress()); break;
    }

    mState.position = mPath.evaluateAtDistance(mDistanceAlongPath);

    bool hasFocus = true;
    switch (mLookMode)
    {
        case ELookMode::Target:
            if (mTarget)
            {
                mLookTarget = mTarget->getPosition() + Vector3(0.0f, mTargetHeight, 0.0f);
                break;
            }
            [[fallthrough]];
        case ELookMode::Tangent:
            mLookTarget = mState.position + mPath.tangentAtDistance(mDistanceAlongPath);
            hasFocus    = false;
            break;
        case ELookMode::LookPath:
            if (mLookPath.isValid() && length > 0.0f)
            {
                mLookTarget = mLookPath.evaluateAtDistance(mLookPath.getLength() * (mDistanceAlongPath / length));
            }
            break;
        case ELookMode::FixedPoint: mLookTarget = mLookAtPoint; break;
    }

    Quaternion const aim = math::lookRotation(mLookTarget - mState.position);
    mState.orientation   = (snap || mOrientationDamping <= 0.0f)
                               ? aim
                               : math::damp(mState.orientation, aim, mOrientationDamping, deltaTime);
    mState.focusPoint    = hasFocus ? std::optional<Vector3>(mLookTarget) : std::nullopt;
    mInitialised         = true;
}
//------------------------------------------------------------------------------------------
void CSplineCamera::drawDebug(IDebugDraw& draw) const
{
    if (!mPath.isValid())
    {
        return;
    }
    ColourValue const pathColour(1.0f, 0.55f, 0.1f);
    ColourValue const lookColour(0.9f, 0.4f, 0.8f);

    auto const samples = mPath.sample(16);
    draw.polyline(samples, pathColour, mPath.isClosed());
    for (Vector3 const& point : mPath.getPoints())
    {
        draw.cross(point, 0.6f, pathColour);
    }

    if (mLookMode == ELookMode::LookPath && mLookPath.isValid())
    {
        auto const lookSamples = mLookPath.sample(8);
        draw.polyline(lookSamples, lookColour * 0.7f, mLookPath.isClosed());
    }

    draw.sphere(mState.position, 0.35f, pathColour, 12);
    draw.line(mState.position, mLookTarget, lookColour);
    draw.cross(mLookTarget, 0.5f, lookColour);
}

} // namespace rtc
