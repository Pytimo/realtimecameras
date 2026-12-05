#include "camera/cthirdpersoncamera.h"

#include "collision/ccollisionworld.h"
#include "debug/idebugdraw.h"
#include "game/cactor.h"
#include "input/scontrollerdata.h"
#include "math/rtc_math.h"

#include <algorithm>
#include <cmath>

namespace rtc {

namespace {

/// Horizontal right vector of a camera at @p azimuth looking back towards its focus.
Vector3 azimuthRight(float const azimuth)
{
    return Vector3(std::cos(azimuth), 0.0f, -std::sin(azimuth));
}

} // namespace
//------------------------------------------------------------------------------------------
CThirdPersonCamera::CThirdPersonCamera(TCameraId const cameraId, std::string name)
    : CGameCamera(cameraId, std::move(name), kType)
{
    mElevation      = mSettings.defaultElevation.valueRadians();
    mDistance       = mSettings.distance;
    mDistanceTarget = mSettings.distance;
}
//------------------------------------------------------------------------------------------
CThirdPersonCamera::~CThirdPersonCamera() = default;
//------------------------------------------------------------------------------------------
Vector3 CThirdPersonCamera::pivotFor(Vector3 const& subjectPosition) const
{
    return subjectPosition + Vector3(0.0f, mSettings.pivotHeight, 0.0f);
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::resetSmoothing()
{
    Vector3 const pivot        = mTarget ? pivotFor(mTarget->getPosition()) : Vector3::ZERO;
    mPivotY                    = pivot.y;
    mPivotYVelocity            = 0.0f;
    mFocus                     = pivot;
    mFocusVelocity             = Vector3::ZERO;
    mLookAhead                 = Vector3::ZERO;
    mLookAheadVelocity         = Vector3::ZERO;
    mDistanceTarget            = std::clamp(mDistanceTarget, mSettings.minDistance, mSettings.maxDistance);
    mDistance                  = mDistanceTarget;
    mCollisionDistance         = 1e6f; // first step clamps this to the ideal distance
    mCollisionDistanceVelocity = 0.0f;
    mTimeSinceLook             = 0.0f;
    mInitialised               = true;
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::snapBehindTarget()
{
    if (!mTarget)
    {
        return;
    }
    mAzimuth        = math::wrapAngle(mTarget->getHeading() + math::kPi);
    mElevation      = mSettings.defaultElevation.valueRadians();
    mDistanceTarget = mSettings.distance;
    resetSmoothing();
    step(SControllerData{}, 0.0f);
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::onActivate(SCameraState const& previous)
{
    if (!mTarget)
    {
        return;
    }

    // Continue from the direction the previous camera was looking from, so the hand-over
    // swings as little as possible. Elevation and distance return to the preferred framing.
    Vector3 const fromPivot = previous.position - pivotFor(mTarget->getPosition());
    if (mSettings.fixedAzimuth)
    {
        mAzimuth = mSettings.fixedAzimuth->valueRadians();
    }
    else if (fromPivot.x * fromPivot.x + fromPivot.z * fromPivot.z > 0.01f)
    {
        mAzimuth = std::atan2(fromPivot.x, fromPivot.z);
    }
    mElevation      = mSettings.defaultElevation.valueRadians();
    mDistanceTarget = mSettings.distance;
    resetSmoothing();
    step(SControllerData{}, 0.0f);
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::update(SControllerData const& input, float const deltaTime)
{
    if (!mTarget)
    {
        return;
    }
    if (!mInitialised)
    {
        snapBehindTarget();
    }
    step(input, deltaTime);
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::step(SControllerData const& input, float const deltaTime)
{
    Vector3 const subject  = mTarget->getPosition();
    Vector3 const pivotNow = pivotFor(subject);

    // Vertical damping: jumps and steps move the view lazily.
    mPivotY = deltaTime > 0.0f
                  ? math::smoothDamp(mPivotY, pivotNow.y, mPivotYVelocity, mSettings.pivotVerticalSmoothTime, deltaTime)
                  : pivotNow.y;
    Vector3 const pivot(pivotNow.x, mPivotY, pivotNow.z);

    // --- Look input -------------------------------------------------------------------
    bool hadLookInput = false;
    if (mSettings.userControl)
    {
        float const mouse = mSettings.mouseSensitivity.valueRadians();
        float const stick = mSettings.stickLookRate.valueRadians() * deltaTime;
        float const dx    = static_cast<float>(input.pointerX.relative) * mouse + input.lookStick.x * stick;
        float const dy    = static_cast<float>(input.pointerY.relative) * mouse - input.lookStick.y * stick;
        hadLookInput      = std::abs(dx) + std::abs(dy) > 1e-6f;

        if (!mSettings.fixedAzimuth)
        {
            mAzimuth = math::wrapAngle(mAzimuth - dx);
        }
        mElevation += dy;
        mDistanceTarget -= input.zoom * mSettings.zoomStep;
    }
    mElevation = std::clamp(mElevation, mSettings.minElevation.valueRadians(), mSettings.maxElevation.valueRadians());
    mDistanceTarget = std::clamp(mDistanceTarget, mSettings.minDistance, mSettings.maxDistance);
    mTimeSinceLook  = hadLookInput ? 0.0f : mTimeSinceLook + deltaTime;

    // --- Azimuth automation -------------------------------------------------------------
    Vector3 horizontalVelocity = mTarget->getVelocity();
    horizontalVelocity.y       = 0.0f;
    float const speed          = horizontalVelocity.length();

    if (mSettings.fixedAzimuth)
    {
        mAzimuth = math::dampAngle(mAzimuth, mSettings.fixedAzimuth->valueRadians(), 4.0f, deltaTime);
    }
    else if (mSettings.autoFollow && mTimeSinceLook > mSettings.autoFollowDelay && speed > mSettings.autoFollowMinSpeed)
    {
        float const behind = std::atan2(horizontalVelocity.x, horizontalVelocity.z) + math::kPi;
        float const rate   = mSettings.autoFollowRate * std::clamp(speed / 4.0f, 0.0f, 1.0f);
        mAzimuth           = math::dampAngle(mAzimuth, behind, rate, deltaTime);
    }

    mDistance = deltaTime > 0.0f ? math::damp(mDistance, mDistanceTarget, 8.0f, deltaTime) : mDistanceTarget;

    // --- Look-ahead and focus -----------------------------------------------------------
    Vector3 desiredLookAhead = horizontalVelocity * mSettings.lookAheadTime;
    if (desiredLookAhead.length() > mSettings.maxLookAhead)
    {
        desiredLookAhead = desiredLookAhead.normalisedCopy() * mSettings.maxLookAhead;
    }
    if (deltaTime > 0.0f)
    {
        mLookAhead = math::smoothDamp(mLookAhead, desiredLookAhead, mLookAheadVelocity, mSettings.lookAheadSmoothTime,
                                      deltaTime);
        mFocus     = math::smoothDamp(mFocus, pivot + mLookAhead, mFocusVelocity, mSettings.focusSmoothTime, deltaTime);
    }
    else
    {
        mFocus = pivot + mLookAhead;
    }

    // The orbit offset is applied unsmoothed, so look input feels immediate while the
    // subject's own motion is smoothed through mFocus.
    Vector3 const right = azimuthRight(mAzimuth);
    Vector3 const ideal =
        mFocus + math::sphericalOffset(mAzimuth, mElevation, mDistance) + right * mSettings.shoulderOffset;

    // --- Occlusion -----------------------------------------------------------------------
    Vector3 const toIdeal       = ideal - pivot;
    float const   idealDistance = toIdeal.length();
    Vector3 const direction     = idealDistance > 1e-4f ? toIdeal / idealDistance : Vector3::UNIT_Z;

    float allowed = idealDistance;
    mDebugHitPoint.reset();
    if (mSettings.collision && mCollisionWorld && idealDistance > 1e-4f)
    {
        if (auto const hit = mCollisionWorld->sphereCast(pivot, direction, idealDistance, mSettings.collisionRadius))
        {
            allowed        = std::max(hit->distance, mSettings.minCollisionDistance);
            mDebugHitPoint = hit->point;
        }
    }
    allowed = std::min(allowed, idealDistance);

    if (allowed < mCollisionDistance || deltaTime <= 0.0f)
    {
        mCollisionDistance         = allowed; // snap in: never show the inside of a wall
        mCollisionDistanceVelocity = 0.0f;
    }
    else
    {
        mCollisionDistance = math::smoothDamp(mCollisionDistance, allowed, mCollisionDistanceVelocity,
                                              mSettings.collisionReturnTime, deltaTime);
    }
    mObstructed = allowed < idealDistance - 1e-3f;

    mState.position    = pivot + direction * mCollisionDistance;
    mState.orientation = math::lookRotation(mFocus - mState.position);
    mState.focusPoint  = mFocus;

    mDebugPivot = pivot;
    mDebugIdeal = ideal;
}
//------------------------------------------------------------------------------------------
void CThirdPersonCamera::drawDebug(IDebugDraw& draw) const
{
    if (!mTarget)
    {
        return;
    }
    ColourValue const pivotColour(1.0f, 0.85f, 0.2f);
    ColourValue const focusColour(0.3f, 0.9f, 1.0f);
    ColourValue const clearColour(0.3f, 1.0f, 0.4f);
    ColourValue const blockedColour(1.0f, 0.25f, 0.2f);

    draw.cross(mDebugPivot, 0.5f, pivotColour);
    draw.cross(mFocus, 0.35f, focusColour);
    draw.line(mDebugPivot, mFocus, focusColour);

    if (mDebugHitPoint)
    {
        draw.line(mDebugPivot, *mDebugHitPoint, blockedColour);
        draw.line(*mDebugHitPoint, mDebugIdeal, ColourValue(0.5f, 0.15f, 0.12f));
        draw.cross(*mDebugHitPoint, 0.4f, blockedColour);
    }
    else
    {
        draw.line(mDebugPivot, mDebugIdeal, clearColour);
    }
    draw.sphere(mDebugIdeal, 0.2f, ColourValue(0.6f, 0.6f, 0.6f), 12);
    draw.sphere(mState.position, mSettings.collisionRadius, mDebugHitPoint ? blockedColour : clearColour, 12);
}

} // namespace rtc
