#include "viewport/cviewport.h"

#include "camera/ccameramanager.h"
#include "camera/ccamerashakemanager.h"
#include "camera/cgamecamera.h"

namespace rtc {

//------------------------------------------------------------------------------------------
CViewport::CViewport(TViewportHandle const handle, SViewportInfo const& viewportInfo, TCameraId const cameraId,
                     bool const active)
    : mViewportInfo(viewportInfo)
    , mHandle(handle)
    , mCameraId(cameraId)
    , mIsActive(active)
    , mZOrder(static_cast<int>(handle))
{
}
//------------------------------------------------------------------------------------------
void CViewport::setCameraId(TCameraId const cameraId)
{
    setCamera(cameraId, STransition::cut());
}
//------------------------------------------------------------------------------------------
void CViewport::setCamera(TCameraId const cameraId, STransition const& transition)
{
    if (cameraId == mCameraId)
    {
        return;
    }
    mPreviousCameraId  = mCameraId;
    mCameraId          = cameraId;
    mPendingActivation = true;

    if (transition.isCut() || !mHasState)
    {
        mTransitionActive = false;
        return;
    }
    mTransition        = transition;
    mTransitionFrom    = mUnshakenState;
    mTransitionElapsed = 0.0f;
    mTransitionActive  = true;
}
//------------------------------------------------------------------------------------------
float CViewport::getTransitionProgress() const
{
    if (!mTransitionActive || mTransition.duration <= 0.0f)
    {
        return 1.0f;
    }
    return math::clamp01(mTransitionElapsed / mTransition.duration);
}
//------------------------------------------------------------------------------------------
void CViewport::setViewportInfo(SViewportInfo const& viewportInfo)
{
    if (!(viewportInfo == mViewportInfo))
    {
        mViewportInfo = viewportInfo;
        mNeedsUpdate  = true;
    }
}
//------------------------------------------------------------------------------------------
bool CViewport::checkUpdate()
{
    // Calling clears the flag (should be called once a frame).
    bool const needsUpdate = mNeedsUpdate;
    mNeedsUpdate           = false;
    return needsUpdate;
}
//------------------------------------------------------------------------------------------
void CViewport::setZOrder(int const zOrder)
{
    if (zOrder == mZOrder)
    {
        return;
    }
    mZOrder      = zOrder;
    mNeedsUpdate = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setAspectRatioOverride(std::optional<float> const aspectRatio)
{
    if (aspectRatio == mAspectRatioOverride)
    {
        return;
    }
    mAspectRatioOverride = aspectRatio;
    mNeedsUpdate         = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setProjection(EProjection const projection)
{
    if (projection == mProjection)
    {
        return;
    }
    mProjection  = projection;
    mNeedsUpdate = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setOrthoWindowHeight(float const height)
{
    if (height == mOrthoWindowHeight)
    {
        return;
    }
    mOrthoWindowHeight = height;
    mNeedsUpdate       = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setClipDistances(float const nearDistance, float const farDistance)
{
    if (nearDistance == mNearClip && farDistance == mFarClip)
    {
        return;
    }
    mNearClip    = nearDistance;
    mFarClip     = farDistance;
    mNeedsUpdate = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setBackgroundColour(ColourValue const& colour)
{
    if (colour == mBackgroundColour)
    {
        return;
    }
    mBackgroundColour = colour;
    mNeedsUpdate      = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setVisibilityMask(std::uint32_t const mask)
{
    if (mask == mVisibilityMask)
    {
        return;
    }
    mVisibilityMask = mask;
    mNeedsUpdate    = true;
}
//------------------------------------------------------------------------------------------
void CViewport::setSkiesEnabled(bool const enabled)
{
    if (enabled == mSkiesEnabled)
    {
        return;
    }
    mSkiesEnabled = enabled;
    mNeedsUpdate  = true;
}
//------------------------------------------------------------------------------------------
void CViewport::update(CCameraManager& cameraManager, CCameraShakeManager const* shakeManager, float const deltaTime)
{
    if (CGameCamera* camera = cameraManager.getCamera(mCameraId))
    {
        if (mPendingActivation)
        {
            camera->onActivate(mHasState ? mUnshakenState : camera->getState());
            mPendingActivation = false;
        }

        SCameraState const& target = camera->getState();
        if (mTransitionActive)
        {
            mTransitionElapsed += deltaTime;
            float const progress = getTransitionProgress();
            if (progress >= 1.0f)
            {
                mTransitionActive = false;
                mUnshakenState    = target;
            }
            else
            {
                float const eased = math::ease(mTransition.easing, progress);
                mUnshakenState    = blendCameraStates(mTransitionFrom, target, eased, mTransition.interpolation);
            }
        }
        else
        {
            mUnshakenState = target;
        }
        mHasState = true;
    }
    // A missing camera leaves the viewport showing its last pose.

    mFinalState =
        (shakeManager && mShakeScale > 0.0f) ? shakeManager->apply(mUnshakenState, mShakeScale) : mUnshakenState;
}

} // namespace rtc
