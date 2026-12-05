#pragma once

#include "ogre/cogredebugdraw.h"
#include "ogre/crendermanager.h"
#include "ogre/crtcapplication.h"
#include "types/rtc_types.h"

#include <memory>

/// Camera parameters: field of view, aspect ratio, clip planes and projection.
///
/// The main view is a first-person camera whose parameters can be changed live. A small
/// top-down view in the corner draws that camera's frustum, so each change is visible from
/// the outside as well as through the lens.
class CParametersApplication final : public rtc::CRtcApplication
{
public:
    explicit CParametersApplication(rtc::SApplicationConfig config);

protected:
    void createScene() override;
    void destroyScene() override;
    bool frameUpdate(float deltaTime) override;
    void drawUi() override;
    void onKeyPressed(rtc::EKey key) override;

private:
    void createCamera();
    void updateParameters(float deltaTime);
    void resetParameters();
    void drawFrustum();

    std::unique_ptr<rtc::CRenderManager> mRenderManager;
    std::unique_ptr<rtc::COgreDebugDraw> mDebugDraw;

    rtc::TCameraId       mCameraId         = rtc::kInvalidCameraId;
    rtc::TCameraId       mOverheadCameraId = rtc::kInvalidCameraId;
    rtc::TViewportHandle mViewport         = rtc::kInvalidViewportHandle;
    rtc::TViewportHandle mOverheadViewport = rtc::kInvalidViewportHandle;

    float mAspectRatio    = 16.0f / 9.0f;
    bool  mOverrideAspect = false;
    bool  mShowOverhead   = true;
};
