#include "cparametersapplication.h"

#include "camera/cfirstpersoncamera.h"
#include "camera/corbitcamera.h"
#include "math/rtc_math.h"
#include "imguidraw.h"
#include "ninjascene.h"
#include "viewport/cviewport.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cmath>

using namespace rtc;

namespace {

constexpr float kMinFov            = 10.0f;
constexpr float kMaxFov            = 120.0f;
constexpr float kFovChangeSpeed    = 30.0f; // degrees per second
constexpr float kMinAspectRatio    = 0.5f;
constexpr float kMaxAspectRatio    = 2.5f;
constexpr float kAspectChangeSpeed = 0.5f; // per second
constexpr float kDefaultFov        = 60.0f;
constexpr float kDefaultNear       = 5.0f;
constexpr float kDefaultFar        = 5000.0f;

constexpr std::array<std::pair<char const*, char const*>, 9> kControls{{
    {"Q / E", "Field of view"},
    {"Z / C", "Aspect ratio (overrides the window's)"},
    {"P", "Perspective / orthographic"},
    {"V", "Toggle the overhead frustum view"},
    {"R", "Reset parameters"},
    {"WASD / arrows", "Move"},
    {"Right mouse", "Look around"},
    {"M", "Toggle mouse capture"},
    {"Esc", "Quit"},
}};

float keyAxis(CInputManager const& input, EKey const decrease, EKey const increase)
{
    return input.isKeyDown(decrease) ? -1.0f : input.isKeyDown(increase) ? 1.0f : 0.0f;
}

} // namespace
//------------------------------------------------------------------------------------------
CParametersApplication::CParametersApplication(SApplicationConfig config)
    : CRtcApplication(std::move(config))
{
}
//------------------------------------------------------------------------------------------
void CParametersApplication::createScene()
{
    demo::createNinjaScene(getSceneManager());
    mRenderManager = std::make_unique<CRenderManager>(getSceneManager(), *getRenderWindow());
    mDebugDraw     = std::make_unique<COgreDebugDraw>(getSceneManager());
    createCamera();
}
//------------------------------------------------------------------------------------------
void CParametersApplication::destroyScene()
{
    mDebugDraw.reset();
    mRenderManager.reset();
}
//------------------------------------------------------------------------------------------
void CParametersApplication::createCamera()
{
    CCameraManager&   cameraMgr   = mRenderManager->getCameraManager();
    CViewportManager& viewportMgr = mRenderManager->getViewportManager();

    auto& camera = cameraMgr.createCamera<CFirstPersonCamera>("RTC_Camera");
    camera.setControllerId(CControlManager::kControllerId_0);
    camera.setPosition(Vector3(0.0f, 120.0f, 600.0f));
    camera.lookAt(Vector3(0.0f, 60.0f, 0.0f));
    mCameraId = camera.getCameraId();

    mViewport           = viewportMgr.createViewport(SViewportInfo(0.0f, 0.0f, 1.0f, 1.0f), mCameraId, true);
    CViewport* viewport = viewportMgr.getViewport(mViewport);
    viewport->setClipDistances(kDefaultNear, kDefaultFar);
    viewport->setVisibilityMask(~COgreDebugDraw::kVisibilityFlag); // the frustum lines are for the overhead view

    // Overhead view: looks straight down, centred on the main camera, orthographic.
    auto& overhead                      = cameraMgr.createCamera<COrbitCamera>("Overhead");
    overhead.settings().userControl     = false;
    overhead.settings().maxElevation    = Angle::degrees(89.9f);
    overhead.settings().focusSmoothTime = 0.05f;
    overhead.setOrbit(Angle::radians(0.0f), Angle::degrees(89.9f), 2000.0f);
    mOverheadCameraId = overhead.getCameraId();

    mOverheadViewport = viewportMgr.createViewport(SViewportInfo(0.70f, 0.60f, 0.28f, 0.37f), mOverheadCameraId, true);
    CViewport* overheadViewport = viewportMgr.getViewport(mOverheadViewport);
    overheadViewport->setZOrder(50);
    overheadViewport->setProjection(EProjection::Orthographic);
    overheadViewport->setOrthoWindowHeight(1800.0f);
    overheadViewport->setClipDistances(10.0f, 5000.0f);
    overheadViewport->setBackgroundColour(ColourValue(0.08f, 0.09f, 0.11f));
    overheadViewport->setShakeScale(0.0f);
}
//------------------------------------------------------------------------------------------
void CParametersApplication::resetParameters()
{
    if (CGameCamera* camera = mRenderManager->getCameraManager().getCamera(mCameraId))
    {
        camera->setFov(Angle::degrees(kDefaultFov));
    }
    CViewport* viewport = mRenderManager->getViewportManager().getViewport(mViewport);
    viewport->setClipDistances(kDefaultNear, kDefaultFar);
    viewport->setProjection(EProjection::Perspective);
    viewport->setAspectRatioOverride(std::nullopt);
    mOverrideAspect = false;
}
//------------------------------------------------------------------------------------------
void CParametersApplication::onKeyPressed(EKey const key)
{
    CViewport* viewport = mRenderManager->getViewportManager().getViewport(mViewport);
    switch (key)
    {
        case EKey::R: resetParameters(); break;
        case EKey::P:
            viewport->setProjection(viewport->getProjection() == EProjection::Perspective ? EProjection::Orthographic
                                                                                          : EProjection::Perspective);
            break;
        case EKey::V:
            mShowOverhead = !mShowOverhead;
            mRenderManager->getViewportManager().setActive(mOverheadViewport, mShowOverhead);
            break;
        case EKey::M: setMouseCaptured(!isMouseCaptured()); break;
        default:      break;
    }
}
//------------------------------------------------------------------------------------------
void CParametersApplication::updateParameters(float const deltaTime)
{
    CGameCamera*         camera   = mRenderManager->getCameraManager().getCamera(mCameraId);
    CViewport*           viewport = mRenderManager->getViewportManager().getViewport(mViewport);
    CInputManager const& input    = getInputManager();

    if (float const fovInput = keyAxis(input, EKey::Q, EKey::E); fovInput != 0.0f)
    {
        float const fov = camera->getFov().valueDegrees() + fovInput * kFovChangeSpeed * deltaTime;
        camera->setFov(Angle::degrees(std::clamp(fov, kMinFov, kMaxFov)));
    }

    if (float const aspectInput = keyAxis(input, EKey::Z, EKey::C); aspectInput != 0.0f)
    {
        if (!mOverrideAspect)
        {
            mAspectRatio    = mRenderManager->getAspectRatio(mViewport);
            mOverrideAspect = true;
        }
        mAspectRatio =
            std::clamp(mAspectRatio + aspectInput * kAspectChangeSpeed * deltaTime, kMinAspectRatio, kMaxAspectRatio);
    }
    viewport->setAspectRatioOverride(mOverrideAspect ? std::optional<float>(mAspectRatio) : std::nullopt);

    // Keep the orthographic view roughly the size of the perspective one at the ninja.
    if (viewport->getProjection() == EProjection::Orthographic)
    {
        float const distance = std::max(50.0f, viewport->getFinalState().position.distance(Vector3(0, 60, 0)));
        float const height   = 2.0f * distance * std::tan(camera->getFov().valueRadians() * 0.5f);
        if (std::abs(height - viewport->getOrthoWindowHeight()) > 0.5f)
        {
            viewport->setOrthoWindowHeight(height);
        }
    }
}
//------------------------------------------------------------------------------------------
bool CParametersApplication::frameUpdate(float const deltaTime)
{
    updateParameters(deltaTime);

    CCameraManager& cameraMgr = mRenderManager->getCameraManager();
    cameraMgr.update(getInputManager().getControlManager(), deltaTime);

    // The overhead view follows the camera it is visualising.
    if (auto* overhead = cameraMgr.getCameraAs<COrbitCamera>(mOverheadCameraId))
    {
        if (CGameCamera const* camera = cameraMgr.getCamera(mCameraId))
        {
            Vector3 focus = camera->getState().position + camera->getState().forward() * 400.0f;
            focus.y       = 0.0f;
            overhead->setFocusPoint(focus);
        }
    }

    mRenderManager->update(deltaTime);
    drawFrustum();
    return true;
}
//------------------------------------------------------------------------------------------
void CParametersApplication::drawFrustum()
{
    mDebugDraw->begin();
    CViewport const*    viewport = mRenderManager->getViewportManager().getViewport(mViewport);
    SCameraState const& state    = viewport->getFinalState();
    float const         aspect   = mRenderManager->getAspectRatio(mViewport);
    float const         farShown = std::min(viewport->getFarClipDistance(), 1400.0f);

    if (viewport->getProjection() == EProjection::Perspective)
    {
        mDebugDraw->frustum(state, aspect, viewport->getNearClipDistance(), farShown, ColourValue(1.0f, 0.8f, 0.3f));
    }
    else
    {
        // An orthographic frustum is a box.
        float const       halfHeight = viewport->getOrthoWindowHeight() * 0.5f;
        float const       halfWidth  = halfHeight * aspect;
        ColourValue const colour(0.4f, 0.9f, 1.0f);
        for (float const distance : {viewport->getNearClipDistance(), farShown})
        {
            Vector3 const                centre = state.position + state.forward() * distance;
            Vector3 const                r      = state.right() * halfWidth;
            Vector3 const                u      = state.up() * halfHeight;
            std::array<Vector3, 4> const corners{centre - r + u, centre + r + u, centre + r - u, centre - r - u};
            mDebugDraw->polyline(corners, colour, true);
            for (Vector3 const& corner : corners)
            {
                mDebugDraw->line(corner, corner - state.forward() * (distance - viewport->getNearClipDistance()),
                                 colour);
            }
        }
    }
    mDebugDraw->cross(Vector3(0, 60, 0), 60.0f, ColourValue(1.0f, 0.3f, 0.3f));
    mDebugDraw->end();
}
//------------------------------------------------------------------------------------------
void CParametersApplication::drawUi()
{
    CGameCamera* camera   = mRenderManager->getCameraManager().getCamera(mCameraId);
    CViewport*   viewport = mRenderManager->getViewportManager().getViewport(mViewport);

    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(340.0f, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Camera Parameters"))
    {
        float fov = camera->getFov().valueDegrees();
        if (ImGui::SliderFloat("Vertical FOV", &fov, kMinFov, kMaxFov, "%.1f deg"))
        {
            camera->setFov(Angle::degrees(fov));
        }

        float const aspect = mRenderManager->getAspectRatio(mViewport);
        if (ImGui::Checkbox("Override aspect ratio", &mOverrideAspect) && mOverrideAspect)
        {
            mAspectRatio = aspect;
        }
        ImGui::BeginDisabled(!mOverrideAspect);
        ImGui::SliderFloat("Aspect ratio", &mAspectRatio, kMinAspectRatio, kMaxAspectRatio, "%.3f");
        ImGui::EndDisabled();

        float const horizontalFov =
            2.0f * std::atan(std::tan(camera->getFov().valueRadians() * 0.5f) * aspect) * 180.0f / math::kPi;
        ImGui::Text("Horizontal FOV  %.1f deg", horizontalFov);
        int left = 0, top = 0, width = 0, height = 0;
        if (mRenderManager->getPixelRect(mViewport, left, top, width, height) && height > 0)
        {
            ImGui::TextDisabled("Viewport %d x %d px (natural aspect %.3f)", width, height,
                                static_cast<float>(width) / static_cast<float>(height));
        }

        ImGui::SeparatorText("Clip planes");
        float nearClip    = viewport->getNearClipDistance();
        float farClip     = viewport->getFarClipDistance();
        bool  clipChanged = ImGui::SliderFloat("Near", &nearClip, 0.5f, 500.0f, "%.1f", ImGuiSliderFlags_Logarithmic);
        clipChanged |= ImGui::SliderFloat("Far", &farClip, 100.0f, 10000.0f, "%.0f", ImGuiSliderFlags_Logarithmic);
        if (clipChanged)
        {
            viewport->setClipDistances(nearClip, std::max(farClip, nearClip + 1.0f));
        }

        ImGui::SeparatorText("Projection");
        int  projection        = viewport->getProjection() == EProjection::Perspective ? 0 : 1;
        bool projectionChanged = ImGui::RadioButton("Perspective", &projection, 0);
        ImGui::SameLine();
        projectionChanged |= ImGui::RadioButton("Orthographic", &projection, 1);
        if (projectionChanged)
        {
            viewport->setProjection(projection == 0 ? EProjection::Perspective : EProjection::Orthographic);
        }

        ImGui::Spacing();
        if (ImGui::Button("Reset"))
        {
            resetParameters();
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Overhead view", &mShowOverhead))
        {
            mRenderManager->getViewportManager().setActive(mOverheadViewport, mShowOverhead);
        }
    }
    ImGui::End();

    if (mShowOverhead)
    {
        int left = 0, top = 0, width = 0, height = 0;
        if (mRenderManager->getPixelRect(mOverheadViewport, left, top, width, height))
        {
            ImDrawList* draw = ImGui::GetBackgroundDrawList();
            demo::addRectOutline(*draw, ImVec2(static_cast<float>(left), static_cast<float>(top)),
                                 ImVec2(static_cast<float>(left + width), static_cast<float>(top + height)),
                                 IM_COL32(255, 255, 255, 120), 2.0f);
            draw->AddText(ImVec2(static_cast<float>(left + 8), static_cast<float>(top + 6)),
                          IM_COL32(230, 230, 230, 255), "Overhead (orthographic): camera frustum");
        }
    }

    drawStatsOverlay();
    drawControlsPanel(kControls, "Parameters");
}
