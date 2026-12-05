#pragma once

#include "camera/ccamerahintmanager.h"
#include "camera/scamerastate.h"
#include "cplayer.h"
#include "cshowcaseworld.h"
#include "ogre/cogredebugdraw.h"
#include "ogre/crendermanager.h"
#include "ogre/crtcapplication.h"

#include <memory>
#include <string>
#include <vector>

namespace rtc {
class CFirstPersonCamera;
class COrbitCamera;
class CSplineCamera;
class CStationaryCamera;
class CThirdPersonCamera;
struct SControllerData;
} // namespace rtc

/// The camera system showcase.
///
/// A small level with a playable character and a zone for each kind of camera behaviour.
/// Camera hints placed over the zones hand the view between cameras as the player moves:
///
///   * Plaza / column garden: a third-person chase camera with collision avoidance
///   * Rail corridor:         a dolly camera that slides along a spline beside the corridor
///   * Courtyard:             a fixed security camera that pans and zooms (entered by a cut)
///   * Arena:                 an overhead preset; the dance floor (a nested, higher-priority
///                            hint) switches to an orbiting camera
///
/// It opens with a fly-through on a spline. A director view (picture-in-picture, split
/// screen or a four-way monitor wall) shows what the camera system is doing: frustums, hint
/// volumes, rails and collision rays. A panel exposes the tuning, and a guided tour drives
/// the character through every zone.
class CShowcaseApplication final : public rtc::CRtcApplication
{
public:
    explicit CShowcaseApplication(rtc::SApplicationConfig config);
    ~CShowcaseApplication() override;

protected:
    void createScene() override;
    void destroyScene() override;
    bool frameUpdate(float deltaTime) override;
    void drawUi() override;
    void onKeyPressed(rtc::EKey key) override;

private:
    enum class EDirectorMode
    {
        Off,
        PictureInPicture,
        Split,
        MonitorWall,
    };

    struct STourStep
    {
        rtc::Vector3 target;
        bool         run;
        float        wait;
        bool         jump;
        bool         stomp;
        char const*  caption;
    };

    // Set-up
    void createCameras();
    void createHints();
    void createViewports();
    void applyDirectorMode(EDirectorMode mode);

    // Per frame
    void                   updateIntro(rtc::SControllerData const& controller, bool& consumedInput);
    void                   updateControlFrame(rtc::SControllerData const& controller);
    showcase::SPlayerInput playerInputFromController(rtc::SControllerData const& controller) const;
    showcase::SPlayerInput tourInput(float deltaTime);
    void                   routeCameraInput();
    void                   updateProps();
    void                   drawDebug();

    // Actions
    void startIntro();
    void endIntro();
    void startTour();
    void stopTour();
    void selectCamera(rtc::TCameraId cameraId);
    void enableHints();
    void addTrauma(float amount);
    void showToast(std::string text);
    void onHintChanged();

    // UI
    void drawCameraPanel();
    void drawViewportLabels();
    void drawToast();
    void drawIntroBanner();

    [[nodiscard]] rtc::CViewport&             gameView();
    [[nodiscard]] rtc::CGameCamera*           camera(rtc::TCameraId id);
    [[nodiscard]] std::vector<rtc::TCameraId> selectableCameras() const;
    [[nodiscard]] std::string                 describe(rtc::STransition const& transition) const;

    std::unique_ptr<showcase::CShowcaseWorld> mWorld;
    std::unique_ptr<showcase::CPlayer>        mPlayer;
    std::unique_ptr<rtc::CRenderManager>      mRenderManager;
    std::unique_ptr<rtc::COgreDebugDraw>      mDebugDraw;
    rtc::CCameraHintManager                   mHints;

    rtc::CThirdPersonCamera* mFollowCam   = nullptr;
    rtc::CThirdPersonCamera* mOverheadCam = nullptr;
    rtc::CSplineCamera*      mRailCam     = nullptr;
    rtc::CStationaryCamera*  mSecurityCam = nullptr;
    rtc::COrbitCamera*       mDanceCam    = nullptr;
    rtc::COrbitCamera*       mDirectorCam = nullptr;
    rtc::CSplineCamera*      mIntroCam    = nullptr;
    rtc::CFirstPersonCamera* mFreeCam     = nullptr;

    rtc::TViewportHandle mGameView        = rtc::kInvalidViewportHandle;
    rtc::TViewportHandle mDirectorView    = rtc::kInvalidViewportHandle;
    rtc::TViewportHandle mSecurityMonitor = rtc::kInvalidViewportHandle;
    rtc::TViewportHandle mRailMonitor     = rtc::kInvalidViewportHandle;
    EDirectorMode        mDirectorMode    = EDirectorMode::Off;

    // Camera-relative controls: the direction "forward" on the stick refers to. It is held
    // over a camera change until the stick is released, so a cut never reverses the player.
    float          mControlYaw       = 0.0f;
    bool           mControlFrameHeld = false;
    rtc::TCameraId mLastGameCamera   = rtc::kInvalidCameraId;

    bool                   mIntroActive = false;
    bool                   mTourActive  = false;
    std::size_t            mTourStep    = 0;
    float                  mTourWait    = 0.0f;
    std::vector<STourStep> mTour;

    std::string mToast;
    float       mToastTime = 0.0f;

    // Options
    bool             mShowUi                  = true;
    bool             mDebugInGameView         = false;
    bool             mShowHints               = true;
    bool             mShowCameraInternals     = true;
    bool             mShowAllCameraInternals  = false;
    bool             mShowCollision           = false;
    bool             mShowFrustum             = true;
    rtc::STransition mManualTransition        = rtc::STransition::blend(1.0f);
    bool             mOverrideHintTransitions = false;
};
