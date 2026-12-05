#include "cshowcaseapplication.h"

#include "camera/cfirstpersoncamera.h"
#include "camera/corbitcamera.h"
#include "camera/csplinecamera.h"
#include "camera/cstationarycamera.h"
#include "camera/cthirdpersoncamera.h"
#include "viewport/cviewport.h"
#include "imguidraw.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

using namespace rtc;
using namespace showcase;

namespace {

constexpr std::array<std::pair<char const*, char const*>, 13> kControls{{
    {"WASD / arrows", "Move (hold Shift to run)"},
    {"Space", "Jump"},
    {"F", "Ground pound (camera shake)"},
    {"Right mouse", "Orbit the camera (M: capture mouse)"},
    {"Mouse wheel", "Zoom"},
    {"V", "Director view: off / PIP / split / monitors"},
    {"1 - 8", "Pick a camera by hand"},
    {"0", "Back to camera hints"},
    {"T", "Guided tour"},
    {"I", "Replay the intro"},
    {"X", "Explosion (big shake)"},
    {"F1", "Hide / show panels"},
    {"Esc", "Quit"},
}};

ImVec4 const kAccent(1.0f, 0.78f, 0.35f, 1.0f);
ImVec4 const kDim(0.65f, 0.67f, 0.72f, 1.0f);

char const* toString(CSplineCamera::EMode const mode)
{
    return mode == CSplineCamera::EMode::Track ? "track" : "timed";
}

} // namespace
//------------------------------------------------------------------------------------------
CShowcaseApplication::CShowcaseApplication(SApplicationConfig config)
    : CRtcApplication(std::move(config))
{
    // The guided tour visits every zone. Waypoints follow open lanes between obstacles.
    using V = Vector3;
    mTour   = {
        {V(14, 0, -6), false, 0.0f, false, false, "Plaza: the follow camera"},
        {V(31, 0, -10), true, 0.5f, false, false, "Column garden: watch the camera dodge columns"},
        {V(31, 0, -36), true, 0.0f, false, false, "Column garden: watch the camera dodge columns"},
        {V(25, 0, -36), false, 0.0f, false, false, "Column garden: auto-follow swings behind"},
        {V(25, 0, -10), true, 0.0f, false, false, "Column garden: auto-follow swings behind"},
        {V(16, 0, 11), true, 0.5f, false, false, "Rail corridor ahead"},
        {V(41, 0, 11), false, 0.0f, true, false, "Rail corridor: a dolly camera on a spline"},
        {V(66, 0, 11), false, 0.0f, false, false, "Rail corridor: a dolly camera on a spline"},
        {V(66, 0, 20), true, 0.0f, false, false, "Back to the follow camera"},
        {V(20, 0, 22), true, 0.0f, false, false, "Back to the follow camera"},
        {V(-12, 0, 28), true, 0.5f, false, false, "Courtyard gate"},
        {V(-24, 0, 28), false, 0.0f, false, false, "Courtyard: a cut to the security camera"},
        {V(-34, 0, 28), false, 1.5f, false, true, "Courtyard: the camera pans and zooms"},
        {V(-30, 0, 21), false, 0.0f, false, false, "Courtyard: the camera pans and zooms"},
        {V(-24, 0, 28), false, 0.0f, false, false, "Courtyard: controls keep their direction"},
        {V(-12, 0, 28), true, 0.0f, false, false, "Leaving: a blend back to the follow camera"},
        {V(-19.4f, 0, -15.4f), true, 0.0f, false, false, "Arena ahead"},
        {V(-30, 0, -30), false, 7.0f, false, false, "Arena: overhead camera, then the dance floor"},
        {V(-19.4f, 0, -15.4f), true, 0.0f, false, false, "Back to the plaza"},
        {V(0, 0, 8), true, 1.0f, false, false, "Back to the plaza"},
    };
}
//------------------------------------------------------------------------------------------
CShowcaseApplication::~CShowcaseApplication() = default;
//------------------------------------------------------------------------------------------
void CShowcaseApplication::createScene()
{
    mWorld = std::make_unique<CShowcaseWorld>(getSceneManager());
    mWorld->build();

    mPlayer = std::make_unique<CPlayer>(getSceneManager(), mWorld->getCollision());
    mPlayer->spawn(layout::kPlayerSpawn, layout::kPlayerSpawnHeading);

    mRenderManager = std::make_unique<CRenderManager>(getSceneManager(), *getRenderWindow());
    mDebugDraw     = std::make_unique<COgreDebugDraw>(getSceneManager());

    createCameras();
    createHints();
    createViewports();

    SApplicationConfig const& config = getConfig();
    if (config.hasArgument("--skip-intro"))
    {
        endIntro();
        gameView().setCameraId(mFollowCam->getCameraId());
    }
    else
    {
        startIntro();
    }
    if (config.hasArgument("--tour"))
    {
        startTour();
    }

    auto const& args = config.extraArguments;
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
    {
        if (args[i] == "--director")
        {
            std::string const& mode = args[i + 1];
            applyDirectorMode(mode == "pip"                          ? EDirectorMode::PictureInPicture
                              : mode == "split"                      ? EDirectorMode::Split
                              : mode == "quad" || mode == "monitors" ? EDirectorMode::MonitorWall
                                                                     : EDirectorMode::Off);
        }
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::destroyScene()
{
    mDebugDraw.reset();
    mRenderManager.reset();
    mPlayer.reset();
    mWorld.reset();
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::createCameras()
{
    CCameraManager&        cameras = mRenderManager->getCameraManager();
    CActor const*          subject = &mPlayer->getActor();
    ICollisionWorld const* walls   = &mWorld->getCollision();

    // The default gameplay camera.
    mFollowCam = &cameras.createCamera<CThirdPersonCamera>("Follow Cam");
    mFollowCam->setTarget(subject);
    mFollowCam->setCollisionWorld(walls);

    // An overhead preset of the same behaviour: fixed angle, no user control.
    mOverheadCam = &cameras.createCamera<CThirdPersonCamera>("Overhead Cam");
    mOverheadCam->setTarget(subject);
    SThirdPersonSettings& overhead = mOverheadCam->settings();
    overhead.fixedAzimuth          = Angle::degrees(0.0f);
    overhead.defaultElevation      = Angle::degrees(58.0f);
    overhead.distance              = 17.0f;
    overhead.maxDistance           = 20.0f;
    overhead.pivotHeight           = 1.0f;
    overhead.userControl           = false;
    overhead.autoFollow            = false;
    overhead.collision             = false;
    overhead.lookAheadTime         = 0.5f;
    mOverheadCam->setFov(Angle::degrees(50.0f));

    mRailCam = &cameras.createCamera<CSplineCamera>("Rail Cam");
    mRailCam->setPath(CCatmullRomSpline(layout::railPath()));
    mRailCam->setMode(CSplineCamera::EMode::Track);
    mRailCam->setTarget(subject);
    mRailCam->setTargetHeight(1.2f);
    mRailCam->setTrackSmoothTime(0.5f);
    mRailCam->setOrientationDamping(6.0f);
    mRailCam->setFov(Angle::degrees(50.0f));

    mSecurityCam = &cameras.createCamera<CStationaryCamera>("Security Cam");
    mSecurityCam->setPosition(layout::kSecurityCameraMount);
    mSecurityCam->setTarget(subject);
    mSecurityCam->setTargetHeight(1.0f);
    mSecurityCam->setOrientationDamping(4.0f);
    mSecurityCam->setAutoZoom(true);
    mSecurityCam->setFramingHeight(5.5f);
    mSecurityCam->setFovLimits(Angle::degrees(14.0f), Angle::degrees(65.0f));

    mDanceCam = &cameras.createCamera<COrbitCamera>("Dance Cam");
    mDanceCam->setTarget(subject);
    SOrbitSettings& dance = mDanceCam->settings();
    dance.focusOffset     = Vector3(0.0f, 1.1f, 0.0f);
    dance.autoRotateSpeed = Angle::degrees(30.0f);
    dance.minDistance     = 2.5f;
    dance.maxDistance     = 12.0f;
    dance.zoomStep        = 0.5f;
    dance.angleDampRate   = 6.0f;
    mDanceCam->setOrbit(Angle::degrees(0.0f), Angle::degrees(12.0f), 5.5f);
    mDanceCam->setFov(Angle::degrees(55.0f));

    mDirectorCam = &cameras.createCamera<COrbitCamera>("Director Cam");
    mDirectorCam->setTarget(subject);
    SOrbitSettings& director = mDirectorCam->settings();
    director.userControl     = false;
    director.focusOffset     = Vector3(0.0f, 1.0f, 0.0f);
    director.autoRotateSpeed = Angle::degrees(5.0f);
    director.focusSmoothTime = 0.8f;
    director.angleDampRate   = 3.0f;
    mDirectorCam->setOrbit(Angle::degrees(35.0f), Angle::degrees(52.0f), 42.0f);
    mDirectorCam->setFov(Angle::degrees(50.0f));

    mIntroCam = &cameras.createCamera<CSplineCamera>("Intro Flyover");
    mIntroCam->setPath(CCatmullRomSpline(layout::introPath()));
    mIntroCam->setLookPath(CCatmullRomSpline(layout::introLookPath()));
    mIntroCam->setMode(CSplineCamera::EMode::Timed);
    mIntroCam->setLookMode(CSplineCamera::ELookMode::LookPath);
    mIntroCam->setDuration(15.0f);
    mIntroCam->setEasing(math::EEasing::SmoothStep);
    mIntroCam->setOrientationDamping(0.0f);
    mIntroCam->setFov(Angle::degrees(55.0f));

    // A detachable debug camera: it takes over wherever the view was and flies freely.
    mFreeCam = &cameras.createCamera<CFirstPersonCamera>("Free Cam");
    mFreeCam->setInheritOnActivate(true);
    mFreeCam->setMoveSpeed(10.0f);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::createHints()
{
    using math::EEasing;
    mHints.setDefaultCamera(mFollowCam->getCameraId(), STransition::blend(1.0f, EEasing::SmoothStep));
    mHints.setStickyMargin(0.75f);

    mHints.addHint(CCameraHint("Rail corridor", layout::kCorridorInterior, mRailCam->getCameraId(), 1,
                               STransition::blend(1.2f, EEasing::SmoothStep)));
    mHints.addHint(CCameraHint("Courtyard", layout::kCourtyardInterior, mSecurityCam->getCameraId(), 1,
                               STransition::cut(), STransition::blend(0.8f, EEasing::EaseOutQuad)));
    mHints.addHint(CCameraHint("Arena", Sphere(layout::kArenaCentre, layout::kArenaRadius), mOverheadCam->getCameraId(),
                               1, STransition::blend(1.4f, EEasing::EaseInOutCubic)));
    mHints.addHint(CCameraHint("Dance floor", Sphere(layout::kArenaCentre, layout::kDaisRadius),
                               mDanceCam->getCameraId(), 2, STransition::blend(1.6f, EEasing::SmootherStep)));
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::createViewports()
{
    CViewportManager&   viewports = mRenderManager->getViewportManager();
    std::uint32_t const sceneOnly = ~COgreDebugDraw::kVisibilityFlag;

    mGameView       = viewports.createViewport(SViewportInfo(), mFollowCam->getCameraId(), true);
    CViewport& game = gameView();
    game.setClipDistances(0.1f, 600.0f);
    game.setVisibilityMask(sceneOnly);

    // Created after the game view so it stacks on top of it for picture-in-picture.
    mDirectorView       = viewports.createViewport(SViewportInfo(), mDirectorCam->getCameraId(), false);
    CViewport* director = viewports.getViewport(mDirectorView);
    director->setClipDistances(0.5f, 800.0f);
    director->setShakeScale(0.0f);

    mSecurityMonitor = viewports.createViewport(SViewportInfo(), mSecurityCam->getCameraId(), false);
    mRailMonitor     = viewports.createViewport(SViewportInfo(), mRailCam->getCameraId(), false);
    for (TViewportHandle const handle : {mSecurityMonitor, mRailMonitor})
    {
        CViewport* monitor = viewports.getViewport(handle);
        monitor->setClipDistances(0.1f, 600.0f);
        monitor->setVisibilityMask(sceneOnly);
        monitor->setShakeScale(0.0f);
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::applyDirectorMode(EDirectorMode const mode)
{
    mDirectorMode               = mode;
    CViewportManager& viewports = mRenderManager->getViewportManager();
    CViewport&        game      = gameView();
    CViewport*        director  = viewports.getViewport(mDirectorView);
    CViewport*        security  = viewports.getViewport(mSecurityMonitor);
    CViewport*        rail      = viewports.getViewport(mRailMonitor);

    director->setActive(mode != EDirectorMode::Off);
    security->setActive(mode == EDirectorMode::MonitorWall);
    rail->setActive(mode == EDirectorMode::MonitorWall);

    switch (mode)
    {
        case EDirectorMode::Off: game.setViewportInfo(SViewportInfo(0.0f, 0.0f, 1.0f, 1.0f)); break;
        case EDirectorMode::PictureInPicture:
            game.setViewportInfo(SViewportInfo(0.0f, 0.0f, 1.0f, 1.0f));
            director->setViewportInfo(SViewportInfo(0.655f, 0.615f, 0.33f, 0.36f));
            break;
        case EDirectorMode::Split:
            game.setViewportInfo(SViewportInfo(0.0f, 0.0f, 0.5f, 1.0f));
            director->setViewportInfo(SViewportInfo(0.5f, 0.0f, 0.5f, 1.0f));
            break;
        case EDirectorMode::MonitorWall:
            game.setViewportInfo(SViewportInfo(0.0f, 0.0f, 0.5f, 0.5f));
            director->setViewportInfo(SViewportInfo(0.5f, 0.0f, 0.5f, 0.5f));
            security->setViewportInfo(SViewportInfo(0.0f, 0.5f, 0.5f, 0.5f));
            rail->setViewportInfo(SViewportInfo(0.5f, 0.5f, 0.5f, 0.5f));
            break;
    }
}
//------------------------------------------------------------------------------------------
CViewport& CShowcaseApplication::gameView()
{
    return *mRenderManager->getViewportManager().getViewport(mGameView);
}
//------------------------------------------------------------------------------------------
CGameCamera* CShowcaseApplication::camera(TCameraId const id)
{
    return mRenderManager->getCameraManager().getCamera(id);
}
//------------------------------------------------------------------------------------------
std::vector<TCameraId> CShowcaseApplication::selectableCameras() const
{
    return {mFollowCam->getCameraId(),   mOverheadCam->getCameraId(), mRailCam->getCameraId(),
            mSecurityCam->getCameraId(), mDanceCam->getCameraId(),    mDirectorCam->getCameraId(),
            mIntroCam->getCameraId(),    mFreeCam->getCameraId()};
}
//------------------------------------------------------------------------------------------
std::string CShowcaseApplication::describe(STransition const& transition) const
{
    if (transition.isCut())
    {
        return "cut";
    }
    char text[128];
    std::snprintf(text, sizeof(text), "%.1fs blend, %s, %s", transition.duration, math::toString(transition.easing),
                  toString(transition.interpolation));
    return text;
}
//------------------------------------------------------------------------------------------
// Actions
//------------------------------------------------------------------------------------------
void CShowcaseApplication::startIntro()
{
    stopTour();
    mIntroActive = true;
    mIntroCam->restart();
    mHints.setEnabled(false);
    gameView().setCamera(mIntroCam->getCameraId(), STransition::cut());
    mPlayer->spawn(layout::kPlayerSpawn, layout::kPlayerSpawnHeading);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::endIntro()
{
    mIntroActive = false;
    gameView().setCamera(mFollowCam->getCameraId(),
                         STransition::blend(2.0f, math::EEasing::SmootherStep, EInterpolation::FocusOrbit));
    mHints.setEnabled(true);
    showToast("Camera hints active: walk into a zone to change camera");
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::startTour()
{
    if (mIntroActive)
    {
        endIntro();
    }
    enableHints();
    mTourActive = true;
    mTourStep   = 0;
    mTourWait   = 0.0f;
    showToast("Guided tour started: move to take over");
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::stopTour()
{
    mTourActive = false;
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::selectCamera(TCameraId const cameraId)
{
    if (mIntroActive)
    {
        mIntroActive = false;
    }
    mHints.setEnabled(false);
    if (cameraId == mIntroCam->getCameraId())
    {
        mIntroCam->restart();
    }
    gameView().setCamera(cameraId, mManualTransition);
    if (CGameCamera const* selected = camera(cameraId))
    {
        showToast("Manual: " + selected->getName() + "  (" + describe(mManualTransition) + ")   press 0 for hints");
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::enableHints()
{
    mHints.setEnabled(true);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::addTrauma(float const amount)
{
    mRenderManager->getCameraManager().getShakeManager().addTrauma(amount);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::showToast(std::string text)
{
    mToast     = std::move(text);
    mToastTime = 3.0f;
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::onHintChanged()
{
    CViewport&         game  = gameView();
    CCameraHint const* hint  = mHints.getActiveHint();
    CGameCamera const* shown = camera(game.getCameraId());
    if (!shown)
    {
        return;
    }
    std::string const place = hint ? hint->getName() : "Open ground";
    showToast(place + "  ->  " + shown->getName() + " (" + toString(shown->getType()) + ")   " +
              describe(game.getTransition().duration > 0.0f && game.isTransitioning() ? game.getTransition()
                                                                                      : STransition::cut()));
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::onKeyPressed(EKey const key)
{
    if (key >= EKey::Num1 && key <= EKey::Num8)
    {
        std::vector<TCameraId> const cameras = selectableCameras();
        auto const index = static_cast<std::size_t>(static_cast<int>(key) - static_cast<int>(EKey::Num1));
        if (index < cameras.size())
        {
            stopTour();
            selectCamera(cameras[index]);
        }
        return;
    }

    switch (key)
    {
        case EKey::Num0:
            enableHints();
            showToast("Camera hints active");
            break;
        case EKey::V:  applyDirectorMode(static_cast<EDirectorMode>((static_cast<int>(mDirectorMode) + 1) % 4)); break;
        case EKey::T:  mTourActive ? stopTour() : startTour(); break;
        case EKey::I:  startIntro(); break;
        case EKey::X:  addTrauma(1.0f); break;
        case EKey::M:  setMouseCaptured(!isMouseCaptured()); break;
        case EKey::F1: mShowUi = !mShowUi; break;
        default:       break;
    }
}
//------------------------------------------------------------------------------------------
// Frame update
//------------------------------------------------------------------------------------------
bool CShowcaseApplication::frameUpdate(float const deltaTime)
{
    SControllerData const& controller = getInputManager().getPrimaryController();
    mToastTime                        = std::max(0.0f, mToastTime - deltaTime);

    bool consumedInput = false;
    updateIntro(controller, consumedInput);
    updateControlFrame(controller);

    // --- The player -----------------------------------------------------------------------
    SPlayerInput input;
    bool const   freeCamActive = gameView().getCameraId() == mFreeCam->getCameraId();
    if (!mIntroActive && !consumedInput && !freeCamActive)
    {
        input = playerInputFromController(controller);
        if (mTourActive)
        {
            if (input.move.squaredLength() > 0.01f || input.jump || input.action)
            {
                stopTour();
                showToast("Tour stopped: you have control");
            }
            else
            {
                input = tourInput(deltaTime);
            }
        }
    }
    Vector3 const toDance = mPlayer->getActor().getPosition() - layout::kArenaCentre;
    mPlayer->setOnDanceFloor(toDance.length() < layout::kDaisRadius);
    mPlayer->update(input, deltaTime);

    if (float const impact = mPlayer->getLandingImpact(); impact > 5.0f)
    {
        addTrauma(std::min(0.5f, (impact - 5.0f) / 12.0f));
    }
    if (mPlayer->didStomp())
    {
        addTrauma(0.65f);
    }

    // --- Cameras --------------------------------------------------------------------------
    routeCameraInput();
    mRenderManager->getCameraManager().update(getInputManager().getControlManager(), deltaTime);

    if (!mIntroActive && mHints.update(mPlayer->getActor().getPosition(), gameView()))
    {
        onHintChanged();
    }
    mHints.setTransitionOverride(mOverrideHintTransitions ? std::optional<STransition>(mManualTransition)
                                                          : std::nullopt);

    CViewport& game = gameView();
    game.setVisibilityMask(mDebugInGameView ? 0xFFFFFFFFu : ~COgreDebugDraw::kVisibilityFlag);

    mRenderManager->update(deltaTime);
    updateProps();
    drawDebug();
    return true;
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::updateIntro(SControllerData const& controller, bool& consumedInput)
{
    if (!mIntroActive)
    {
        return;
    }
    bool const skip = controller.wasPressed(kButton_Jump) || controller.wasPressed(kButton_Start);
    if (skip || mIntroCam->isFinished())
    {
        endIntro();
        consumedInput = skip;
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::updateControlFrame(SControllerData const& controller)
{
    CViewport&      game      = gameView();
    TCameraId const cam       = game.getCameraId();
    bool const      stickHeld = controller.moveStick.lengthSquared() > 0.04f;

    if (cam != mLastGameCamera)
    {
        mLastGameCamera = cam;
        if (stickHeld && mLastGameCamera != kInvalidCameraId)
        {
            mControlFrameHeld = true;
        }
    }
    if (mControlFrameHeld && !stickHeld)
    {
        mControlFrameHeld = false;
    }
    if (!mControlFrameHeld && game.hasState())
    {
        float pitch = 0.0f;
        math::forwardToYawPitch(game.getUnshakenState().forward(), mControlYaw, pitch);
    }
}
//------------------------------------------------------------------------------------------
SPlayerInput CShowcaseApplication::playerInputFromController(SControllerData const& controller) const
{
    // Stick "up" moves away from the camera, using the (possibly held) control frame.
    Vector3 const forward(-std::sin(mControlYaw), 0.0f, -std::cos(mControlYaw));
    Vector3 const right(std::cos(mControlYaw), 0.0f, -std::sin(mControlYaw));

    SPlayerInput input;
    input.move   = forward * controller.moveStick.y + right * controller.moveStick.x;
    input.run    = controller.isHeld(kButton_Boost);
    input.jump   = controller.wasPressed(kButton_Jump);
    input.action = controller.wasPressed(kButton_Action);
    return input;
}
//------------------------------------------------------------------------------------------
SPlayerInput CShowcaseApplication::tourInput(float const deltaTime)
{
    SPlayerInput input;
    if (mTour.empty())
    {
        return input;
    }
    STourStep const& step = mTour[mTourStep];

    if (mTourWait > 0.0f)
    {
        mTourWait -= deltaTime;
        if (mTourWait <= 0.0f)
        {
            mTourStep = (mTourStep + 1) % mTour.size();
        }
        return input;
    }

    Vector3 toTarget = step.target - mPlayer->getActor().getPosition();
    toTarget.y       = 0.0f;
    if (toTarget.length() < 0.7f)
    {
        input.jump   = step.jump;
        input.action = step.stomp;
        mTourWait    = std::max(step.wait, 0.01f);
        return input;
    }
    input.move = toTarget.normalisedCopy();
    input.run  = step.run;
    return input;
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::routeCameraInput()
{
    // Only the camera on screen listens to the mouse/stick, and only if it is a camera the
    // player is meant to steer. Hidden cameras keep their own pose.
    TCameraId const shown = gameView().getCameraId();
    for (auto const& [id, cam] : mRenderManager->getCameraManager().getCameras())
    {
        bool const steerable = cam.get() == mFollowCam || cam.get() == mDanceCam || cam.get() == mFreeCam;
        cam->setControllerId(steerable && id == shown ? CControlManager::kControllerId_0
                                                      : CControlManager::kControllerId_None);
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::updateProps()
{
    mWorld->setPropPose(CShowcaseWorld::EProp::SecurityCamera, mSecurityCam->getState().position,
                        mSecurityCam->getState().orientation);
    mWorld->setPropPose(CShowcaseWorld::EProp::RailCamera, mRailCam->getState().position,
                        mRailCam->getState().orientation);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawDebug()
{
    mDebugDraw->begin();
    bool const visible = mDirectorMode != EDirectorMode::Off || mDebugInGameView;
    if (!visible)
    {
        mDebugDraw->end();
        return;
    }
    IDebugDraw& draw = *mDebugDraw;

    if (mShowHints)
    {
        mHints.drawDebug(draw);
    }
    if (mShowCollision)
    {
        for (AxisAlignedBox const& box : mWorld->getCollision().getBoxes())
        {
            draw.box(box, ColourValue(0.55f, 0.55f, 0.6f));
        }
    }

    CViewport& game = gameView();
    if (mShowCameraInternals)
    {
        // The rail is always worth seeing; other internals for the camera on screen, or all.
        mRailCam->drawDebug(draw);
        for (auto const& [id, cam] : mRenderManager->getCameraManager().getCameras())
        {
            bool const isOnScreen = id == game.getCameraId() || id == game.getPreviousCameraId();
            bool const skip       = cam.get() == mDirectorCam || cam.get() == mRailCam ||
                              (cam.get() == mIntroCam && !mIntroActive) || cam.get() == mFreeCam;
            if (!skip && (mShowAllCameraInternals || isOnScreen))
            {
                cam->drawDebug(draw);
            }
        }
    }

    if (mShowFrustum && game.hasState())
    {
        SCameraState const& state  = game.getFinalState();
        float const         aspect = mRenderManager->getAspectRatio(mGameView);
        ColourValue const   frustumColour =
            game.isTransitioning() ? ColourValue(1.0f, 0.45f, 0.85f) : ColourValue(1.0f, 0.95f, 0.4f);
        draw.frustum(state, aspect, 0.3f, 9.0f, frustumColour);
        if (state.focusPoint)
        {
            draw.line(state.position, *state.focusPoint, ColourValue(0.4f, 0.9f, 1.0f));
        }
        if (game.isTransitioning())
        {
            // Where the transition is heading.
            if (CGameCamera const* target = camera(game.getCameraId()))
            {
                draw.frustum(target->getState(), aspect, 0.3f, 4.0f, ColourValue(1.0f, 1.0f, 1.0f, 0.6f));
            }
        }
    }

    CActor const& actor = mPlayer->getActor();
    draw.circle(actor.getPosition() + Vector3(0, 0.05f, 0), Vector3::UNIT_Y, actor.getRadius(), ColourValue::White, 20);
    Vector3 velocity = actor.getVelocity();
    velocity.y       = 0.0f;
    if (velocity.squaredLength() > 0.1f)
    {
        draw.arrow(actor.getPosition() + Vector3(0, 0.1f, 0),
                   actor.getPosition() + Vector3(0, 0.1f, 0) + velocity * 0.4f, ColourValue(0.3f, 1.0f, 0.4f));
    }

    mDebugDraw->end();
}
//------------------------------------------------------------------------------------------
// UI
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawUi()
{
    drawViewportLabels();
    drawToast();
    if (mIntroActive)
    {
        drawIntroBanner();
    }
    if (mShowUi)
    {
        drawCameraPanel();
        drawControlsPanel(kControls, "Controls");
        drawStatsOverlay();
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawViewportLabels()
{
    ImDrawList*             draw      = ImGui::GetBackgroundDrawList();
    CViewportManager const& viewports = mRenderManager->getViewportManager();

    auto label = [&](TViewportHandle const handle, std::string const& text, ImU32 const colour, bool const border) {
        CViewport const* viewport = viewports.getViewport(handle);
        int              left = 0, top = 0, width = 0, height = 0;
        if (!viewport || !viewport->isActive() || !mRenderManager->getPixelRect(handle, left, top, width, height))
        {
            return;
        }
        ImVec2 const topLeft(static_cast<float>(left), static_cast<float>(top));
        if (border)
        {
            demo::addRectOutline(*draw, topLeft,
                                 ImVec2(static_cast<float>(left + width), static_cast<float>(top + height)),
                                 IM_COL32(255, 255, 255, 110), 2.0f);
        }
        ImVec2 const size = ImGui::CalcTextSize(text.c_str());
        // Keep labels on the window's left edge clear of the side panel.
        float const x = topLeft.x + ((mShowUi && left == 0) ? 380.0f : 10.0f);
        draw->AddRectFilled(ImVec2(x - 4, topLeft.y + 8), ImVec2(x + size.x + 6, topLeft.y + 12 + size.y),
                            IM_COL32(0, 0, 0, 140), 4.0f);
        draw->AddText(ImVec2(x + 1, topLeft.y + 10), colour, text.c_str());
    };

    bool const multiple = mDirectorMode != EDirectorMode::Off;
    if (CGameCamera const* shown = camera(gameView().getCameraId()); shown && multiple)
    {
        label(mGameView, "Game: " + shown->getName(), IM_COL32(255, 214, 120, 255),
              mDirectorMode == EDirectorMode::MonitorWall);
    }
    label(mDirectorView, "Director view: frustum, hints, rails, collision rays", IM_COL32(200, 200, 255, 255), true);
    label(mSecurityMonitor, "Monitor: Security Cam (stationary, auto-zoom)", IM_COL32(230, 230, 230, 255), true);
    label(mRailMonitor, "Monitor: Rail Cam (spline, track)", IM_COL32(230, 230, 230, 255), true);
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawToast()
{
    if (mToastTime <= 0.0f || mToast.empty())
    {
        return;
    }
    ImGuiIO const& io    = ImGui::GetIO();
    float const    alpha = std::min(1.0f, mToastTime / 0.5f);
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, 18.0f), ImGuiCond_Always, ImVec2(0.5f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.7f * alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    if (ImGui::Begin("##toast", nullptr, flags))
    {
        ImGui::TextColored(kAccent, "%s", mToast.c_str());
    }
    ImGui::End();
    ImGui::PopStyleVar();
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawIntroBanner()
{
    ImGuiIO const& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y - 40.0f), ImGuiCond_Always,
                            ImVec2(0.5f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.55f);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    if (ImGui::Begin("##intro", nullptr, flags))
    {
        ImGui::TextColored(kAccent, "REAL-TIME CAMERAS");
        ImGui::SameLine();
        ImGui::TextUnformatted("  a fly-through on a spline, with a second spline to look along");
        ImGui::ProgressBar(mIntroCam->getProgress(), ImVec2(560.0f, 4.0f), "");
        ImGui::TextColored(kDim, "Press Space or Enter to skip");
    }
    ImGui::End();
}
//------------------------------------------------------------------------------------------
void CShowcaseApplication::drawCameraPanel()
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(300.0f, 100.0f), ImVec2(500.0f, ImGui::GetIO().DisplaySize.y - 320.0f));
    if (!ImGui::Begin("Camera System"))
    {
        ImGui::End();
        return;
    }

    CViewport&         game  = gameView();
    CGameCamera const* shown = camera(game.getCameraId());
    CCameraHint const* hint  = mHints.getActiveHint();

    // --- Status ------------------------------------------------------------------------
    ImGui::TextColored(kDim, "Camera");
    ImGui::SameLine(80.0f);
    if (shown)
    {
        ImGui::TextColored(kAccent, "%s", shown->getName().c_str());
        ImGui::SameLine();
        ImGui::TextColored(kDim, "(%s)", toString(shown->getType()));
    }
    ImGui::TextColored(kDim, "Hint");
    ImGui::SameLine(80.0f);
    if (mIntroActive)
    {
        ImGui::TextUnformatted("intro playing");
    }
    else if (!mHints.isEnabled())
    {
        ImGui::TextUnformatted("off (manual camera)");
    }
    else
    {
        ImGui::Text("%s", hint ? hint->getName().c_str() : "none: default camera");
    }
    ImGui::TextColored(kDim, "Blend");
    ImGui::SameLine(80.0f);
    if (game.isTransitioning())
    {
        CGameCamera const* previous = camera(game.getPreviousCameraId());
        char               overlay[96];
        std::snprintf(overlay, sizeof(overlay), "%s -> %s", previous ? previous->getName().c_str() : "?",
                      shown ? shown->getName().c_str() : "?");
        ImGui::ProgressBar(game.getTransitionProgress(), ImVec2(-1.0f, 0.0f), overlay);
    }
    else
    {
        ImGui::TextColored(kDim, "idle");
    }
    ImGui::TextColored(kDim, "Controls");
    ImGui::SameLine(80.0f);
    if (mControlFrameHeld)
    {
        ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.45f, 1.0f), "held from previous camera");
    }
    else
    {
        ImGui::TextUnformatted("relative to this camera");
    }
    float const trauma = mRenderManager->getCameraManager().getShakeManager().getTrauma();
    ImGui::TextColored(kDim, "Trauma");
    ImGui::SameLine(80.0f);
    ImGui::ProgressBar(trauma, ImVec2(-1.0f, 0.0f), trauma > 0.0f ? nullptr : "calm");

    // --- Views -------------------------------------------------------------------------
    if (ImGui::CollapsingHeader("Viewports", ImGuiTreeNodeFlags_DefaultOpen))
    {
        int  mode    = static_cast<int>(mDirectorMode);
        bool changed = ImGui::RadioButton("Game only", &mode, 0);
        ImGui::SameLine();
        changed |= ImGui::RadioButton("PIP", &mode, 1);
        ImGui::SameLine();
        changed |= ImGui::RadioButton("Split", &mode, 2);
        ImGui::SameLine();
        changed |= ImGui::RadioButton("Monitors", &mode, 3);
        if (changed)
        {
            applyDirectorMode(static_cast<EDirectorMode>(mode));
        }
        ImGui::Checkbox("Hint volumes", &mShowHints);
        ImGui::SameLine(170.0f);
        ImGui::Checkbox("Frustum", &mShowFrustum);
        ImGui::Checkbox("Camera internals", &mShowCameraInternals);
        ImGui::SameLine(170.0f);
        ImGui::Checkbox("...of every camera", &mShowAllCameraInternals);
        ImGui::Checkbox("Collision boxes", &mShowCollision);
        ImGui::SameLine(170.0f);
        ImGui::Checkbox("Lines in game view", &mDebugInGameView);
        if (mDirectorMode != EDirectorMode::Off)
        {
            SOrbitSettings& director     = mDirectorCam->settings();
            float           distance     = mDirectorCam->getDistance();
            float           elevation    = mDirectorCam->getElevation().valueDegrees();
            float           spin         = director.autoRotateSpeed.valueDegrees();
            bool            orbitChanged = ImGui::SliderFloat("Director distance", &distance, 8.0f, 120.0f, "%.0f m");
            orbitChanged |= ImGui::SliderFloat("Director elevation", &elevation, 5.0f, 89.0f, "%.0f deg");
            if (orbitChanged)
            {
                mDirectorCam->setOrbit(mDirectorCam->getAzimuth(), Angle::degrees(elevation), distance);
            }
            if (ImGui::SliderFloat("Director spin", &spin, -30.0f, 30.0f, "%.0f deg/s"))
            {
                director.autoRotateSpeed = Angle::degrees(spin);
            }
        }
    }

    // --- Camera selection ---------------------------------------------------------------
    if (ImGui::CollapsingHeader("Cameras and transitions", ImGuiTreeNodeFlags_DefaultOpen))
    {
        bool hints = mHints.isEnabled();
        if (ImGui::Checkbox("Use camera hints", &hints))
        {
            if (hints)
            {
                enableHints();
            }
            else
            {
                mHints.setEnabled(false);
            }
        }
        ImGui::TextColored(kDim, "Pick a camera (turns hints off):");
        int index = 1;
        for (TCameraId const id : selectableCameras())
        {
            CGameCamera const* candidate = camera(id);
            char               text[96];
            std::snprintf(text, sizeof(text), "%d  %s", index++, candidate->getName().c_str());
            if (ImGui::Selectable(text, id == game.getCameraId(), 0, ImVec2(170.0f, 0.0f)))
            {
                stopTour();
                selectCamera(id);
            }
            ImGui::SameLine(190.0f);
            if (candidate->getType() == ECameraType::Spline)
            {
                ImGui::TextColored(kDim, "%s (%s)", toString(candidate->getType()),
                                   toString(static_cast<CSplineCamera const*>(candidate)->getMode()));
            }
            else
            {
                ImGui::TextColored(kDim, "%s", toString(candidate->getType()));
            }
        }

        ImGui::SeparatorText("Transition for picked cameras");
        ImGui::SliderFloat("Duration", &mManualTransition.duration, 0.0f, 4.0f,
                           mManualTransition.duration > 0.0f ? "%.2f s" : "cut");
        if (ImGui::BeginCombo("Easing", math::toString(mManualTransition.easing)))
        {
            for (math::EEasing const easing : math::allEasings())
            {
                if (ImGui::Selectable(math::toString(easing), easing == mManualTransition.easing))
                {
                    mManualTransition.easing = easing;
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::BeginCombo("Path", toString(mManualTransition.interpolation)))
        {
            for (EInterpolation const interpolation : allInterpolations())
            {
                if (ImGui::Selectable(toString(interpolation), interpolation == mManualTransition.interpolation))
                {
                    mManualTransition.interpolation = interpolation;
                }
            }
            ImGui::EndCombo();
        }
        ImGui::Checkbox("Hints use this transition too", &mOverrideHintTransitions);
    }

    // --- Follow camera ------------------------------------------------------------------
    if (ImGui::CollapsingHeader("Follow camera"))
    {
        SThirdPersonSettings& s = mFollowCam->settings();
        ImGui::SliderFloat("Distance", &s.distance, s.minDistance, s.maxDistance, "%.1f m");
        ImGui::SliderFloat("Pivot height", &s.pivotHeight, 0.5f, 2.5f, "%.2f m");
        ImGui::SliderFloat("Shoulder offset", &s.shoulderOffset, -1.5f, 1.5f, "%.2f m");
        float elevation = s.defaultElevation.valueDegrees();
        if (ImGui::SliderFloat("Default elevation", &elevation, -10.0f, 60.0f, "%.0f deg"))
        {
            s.defaultElevation = Angle::degrees(elevation);
        }
        ImGui::SliderFloat("Lag (smooth time)", &s.focusSmoothTime, 0.0f, 0.8f, "%.2f s");
        ImGui::SliderFloat("Vertical lag", &s.pivotVerticalSmoothTime, 0.0f, 1.0f, "%.2f s");
        ImGui::SliderFloat("Look-ahead", &s.lookAheadTime, 0.0f, 1.0f, "%.2f s");
        ImGui::Checkbox("Auto-follow", &s.autoFollow);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(120.0f);
        ImGui::SliderFloat("delay", &s.autoFollowDelay, 0.0f, 4.0f, "%.1f s");
        ImGui::Checkbox("Avoid occlusion", &s.collision);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(120.0f);
        ImGui::SliderFloat("radius", &s.collisionRadius, 0.05f, 1.0f, "%.2f m");
        ImGui::SliderFloat("Return time", &s.collisionReturnTime, 0.0f, 1.5f, "%.2f s");
        float fov = mFollowCam->getFov().valueDegrees();
        if (ImGui::SliderFloat("Field of view", &fov, 30.0f, 100.0f, "%.0f deg"))
        {
            mFollowCam->setFov(Angle::degrees(fov));
        }
        if (ImGui::Button("Snap behind player"))
        {
            mFollowCam->snapBehindTarget();
        }
        ImGui::SameLine();
        ImGui::TextColored(mFollowCam->isObstructed() ? ImVec4(1.0f, 0.4f, 0.35f, 1.0f) : kDim,
                           mFollowCam->isObstructed() ? "occluded: pulled in" : "clear view");
    }

    // --- Shake -------------------------------------------------------------------------
    if (ImGui::CollapsingHeader("Camera shake"))
    {
        CCameraShakeManager& shake = mRenderManager->getCameraManager().getShakeManager();
        SShakeSettings&      s     = shake.settings();
        if (ImGui::Button("Bump (0.3)"))
        {
            addTrauma(0.3f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Hit (0.6)"))
        {
            addTrauma(0.6f);
        }
        ImGui::SameLine();
        if (ImGui::Button("Explosion (1.0)"))
        {
            addTrauma(1.0f);
        }
        float yaw   = s.maxYaw.valueDegrees();
        float pitch = s.maxPitch.valueDegrees();
        float roll  = s.maxRoll.valueDegrees();
        if (ImGui::SliderFloat("Max yaw", &yaw, 0.0f, 20.0f, "%.1f deg"))
        {
            s.maxYaw = Angle::degrees(yaw);
        }
        if (ImGui::SliderFloat("Max pitch", &pitch, 0.0f, 20.0f, "%.1f deg"))
        {
            s.maxPitch = Angle::degrees(pitch);
        }
        if (ImGui::SliderFloat("Max roll", &roll, 0.0f, 20.0f, "%.1f deg"))
        {
            s.maxRoll = Angle::degrees(roll);
        }
        ImGui::SliderFloat("Max offset", &s.maxOffset, 0.0f, 1.0f, "%.2f m");
        ImGui::SliderFloat("Frequency", &s.frequency, 1.0f, 40.0f, "%.1f");
        ImGui::SliderFloat("Recovery", &s.decayPerSecond, 0.1f, 4.0f, "%.2f / s");
        ImGui::SliderFloat("Exponent", &s.exponent, 1.0f, 4.0f, "%.1f");
    }

    // --- Demo ---------------------------------------------------------------------------
    ImGui::Separator();
    if (ImGui::Button(mTourActive ? "Stop tour (T)" : "Guided tour (T)"))
    {
        mTourActive ? stopTour() : startTour();
    }
    ImGui::SameLine();
    if (ImGui::Button("Replay intro (I)"))
    {
        startIntro();
    }
    if (mTourActive && !mTour.empty())
    {
        ImGui::TextColored(kAccent, "Tour: %s", mTour[mTourStep].caption);
    }

    ImGui::End();
}
