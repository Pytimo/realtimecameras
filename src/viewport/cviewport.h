#pragma once

#include "camera/scamerastate.h"
#include "types/rtc_types.h"

#include "math/colour.h"

#include <cstdint>
#include <optional>

namespace rtc {

class CCameraManager;
class CCameraShakeManager;

enum class EProjection
{
    Perspective,
    Orthographic,
};

/// A region of the screen that presents one camera.
///
/// The viewport owns the presentation side of the camera system: which camera is shown, the
/// transition from the previously shown camera, camera shake, and projection settings. It
/// knows nothing about the renderer; an engine adapter (e.g. CRenderManager for OGRE) mirrors it.
class CViewport
{
public:
    CViewport(TViewportHandle handle, SViewportInfo const& viewportInfo, TCameraId cameraId, bool active);

    CViewport(CViewport const&)            = delete;
    CViewport& operator=(CViewport const&) = delete;

    // --- Camera -------------------------------------------------------------------------
    /// Switches to @p cameraId immediately (a cut).
    void setCameraId(TCameraId cameraId);
    /// Switches to @p cameraId using @p transition. Starting a new transition while one is
    /// running begins from whatever the viewport currently shows, so there is never a pop.
    void setCamera(TCameraId cameraId, STransition const& transition);

    [[nodiscard]] TCameraId          getCameraId() const { return mCameraId; }
    [[nodiscard]] TCameraId          getPreviousCameraId() const { return mPreviousCameraId; }
    [[nodiscard]] bool               isTransitioning() const { return mTransitionActive; }
    [[nodiscard]] float              getTransitionProgress() const;
    [[nodiscard]] STransition const& getTransition() const { return mTransition; }

    // --- Layout -------------------------------------------------------------------------
    void                          setActive(bool const active) { mIsActive = active; }
    [[nodiscard]] bool            isActive() const { return mIsActive; }
    [[nodiscard]] TViewportHandle getHandle() const { return mHandle; }

    void                               setViewportInfo(SViewportInfo const& viewportInfo);
    [[nodiscard]] SViewportInfo const& getViewportInfo() const { return mViewportInfo; }

    /// Returns true once after the layout or presentation settings change (for the renderer).
    bool checkUpdate();

    /// Stacking order; higher draws on top. Defaults to the handle.
    void              setZOrder(int zOrder);
    [[nodiscard]] int getZOrder() const { return mZOrder; }

    // --- Presentation -------------------------------------------------------------------
    /// Overrides the aspect ratio normally derived from the viewport's pixel size.
    void                               setAspectRatioOverride(std::optional<float> aspectRatio);
    [[nodiscard]] std::optional<float> getAspectRatioOverride() const { return mAspectRatioOverride; }

    void                      setProjection(EProjection projection);
    [[nodiscard]] EProjection getProjection() const { return mProjection; }
    /// Height of the visible area for orthographic projection, in world units.
    void                setOrthoWindowHeight(float height);
    [[nodiscard]] float getOrthoWindowHeight() const { return mOrthoWindowHeight; }

    void                setClipDistances(float nearDistance, float farDistance);
    [[nodiscard]] float getNearClipDistance() const { return mNearClip; }
    [[nodiscard]] float getFarClipDistance() const { return mFarClip; }

    void                             setBackgroundColour(ColourValue const& colour);
    [[nodiscard]] ColourValue const& getBackgroundColour() const { return mBackgroundColour; }

    /// Only scene objects whose visibility flags intersect this mask are drawn.
    void                        setVisibilityMask(std::uint32_t mask);
    [[nodiscard]] std::uint32_t getVisibilityMask() const { return mVisibilityMask; }

    void               setSkiesEnabled(bool enabled);
    [[nodiscard]] bool getSkiesEnabled() const { return mSkiesEnabled; }

    /// Multiplier for camera shake in this viewport; 0 disables it (e.g. a debug view).
    void                setShakeScale(float const scale) { mShakeScale = scale; }
    [[nodiscard]] float getShakeScale() const { return mShakeScale; }

    // --- Output -------------------------------------------------------------------------
    /// Evaluates the current camera, the running transition and shake.
    void update(CCameraManager& cameraManager, CCameraShakeManager const* shakeManager, float deltaTime);

    /// What the viewport presents this frame, including shake.
    [[nodiscard]] SCameraState const& getFinalState() const { return mFinalState; }
    /// What the viewport presents before shake; transitions start from here.
    [[nodiscard]] SCameraState const& getUnshakenState() const { return mUnshakenState; }
    [[nodiscard]] bool                hasState() const { return mHasState; }

private:
    SViewportInfo   mViewportInfo;
    TViewportHandle mHandle;
    TCameraId       mCameraId;
    TCameraId       mPreviousCameraId = kInvalidCameraId;
    bool            mIsActive;
    bool            mNeedsUpdate = true;
    int             mZOrder;

    std::optional<float> mAspectRatioOverride;
    EProjection          mProjection        = EProjection::Perspective;
    float                mOrthoWindowHeight = 100.0f;
    float                mNearClip          = 0.1f;
    float                mFarClip           = 1000.0f;
    ColourValue          mBackgroundColour  = ColourValue::Black;
    std::uint32_t        mVisibilityMask    = 0xFFFFFFFFu;
    bool                 mSkiesEnabled      = true;
    float                mShakeScale        = 1.0f;

    bool         mPendingActivation = true;
    bool         mTransitionActive  = false;
    STransition  mTransition;
    float        mTransitionElapsed = 0.0f;
    SCameraState mTransitionFrom;

    bool         mHasState = false;
    SCameraState mUnshakenState;
    SCameraState mFinalState;
};

} // namespace rtc
