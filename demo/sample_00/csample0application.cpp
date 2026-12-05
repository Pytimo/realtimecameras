#include "csample0application.h"

#include "camera/cfirstpersoncamera.h"
#include "math/rtc_math.h"
#include "imguidraw.h"
#include "ninjascene.h"
#include "viewport/cviewport.h"

#include <imgui.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cmath>
#include <string>

using namespace rtc;

namespace {

constexpr std::array<std::pair<char const*, char const*>, 7> kControls{{
    {"Enter", "Add a camera / viewport"},
    {"Backspace", "Remove the last camera"},
    {"Tab / click", "Focus a viewport"},
    {"WASD / arrows", "Move the focused camera"},
    {"Right mouse", "Look around"},
    {"M", "Toggle mouse capture"},
    {"Esc", "Quit"},
}};

} // namespace
//------------------------------------------------------------------------------------------
CSample0Application::CSample0Application(SApplicationConfig config)
    : CRtcApplication(std::move(config))
    , mViewportList(kMaxCameras, kInvalidViewportHandle)
{
}
//------------------------------------------------------------------------------------------
void CSample0Application::createScene()
{
    demo::createNinjaScene(getSceneManager());
    mRenderManager = std::make_unique<CRenderManager>(getSceneManager(), *getRenderWindow());
    addCamera(); // create the default camera

    // --cameras N starts with N viewports (handy for screenshots and testing).
    auto const& args = getConfig().extraArguments;
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
    {
        if (args[i] == "--cameras")
        {
            int const count = std::clamp(std::atoi(args[i + 1].c_str()), 1, kMaxCameras);
            while (mNumCameras < count)
            {
                addCamera();
            }
        }
    }
}
//------------------------------------------------------------------------------------------
void CSample0Application::destroyScene()
{
    mRenderManager.reset();
}
//------------------------------------------------------------------------------------------
void CSample0Application::onKeyPressed(EKey const key)
{
    if (key == EKey::Tab && mNumCameras > 0)
    {
        setFocus((mFocusedViewport + 1) % mNumCameras);
    }
    else if (key == EKey::M)
    {
        setMouseCaptured(!isMouseCaptured());
    }
}
//------------------------------------------------------------------------------------------
bool CSample0Application::frameUpdate(float const deltaTime)
{
    SControllerData const& ctrlData = getInputManager().getPrimaryController();

    if (ctrlData.wasPressed(kButton_Start))
    {
        addCamera();
    }
    else if (ctrlData.wasPressed(kButton_Back))
    {
        removeCamera();
    }
    if (getInputManager().isMouseButtonDown(EMouseButton::Left) && !isMouseCaptured())
    {
        focusViewportUnderCursor();
    }

    mRenderManager->getCameraManager().update(getInputManager().getControlManager(), deltaTime);
    mRenderManager->update(deltaTime);
    return true;
}
//------------------------------------------------------------------------------------------
SViewportInfo CSample0Application::getViewportInfo(int const index, int const numCameras) const
{
    // The original layout: one camera fills the window, two split it vertically, three or
    // four use quadrants.
    SViewportInfo viewportInfo(0.0f, 0.0f, 1.0f, 1.0f);
    viewportInfo.left   = static_cast<float>(index % 2) * 0.5f;
    viewportInfo.top    = static_cast<float>(index / 2) * 0.5f;
    viewportInfo.width  = numCameras > 1 ? 0.5f : 1.0f;
    viewportInfo.height = numCameras > 2 ? 0.5f : 1.0f;
    return viewportInfo;
}
//------------------------------------------------------------------------------------------
void CSample0Application::updateActiveViewports()
{
    CViewportManager& viewportMgr = mRenderManager->getViewportManager();
    for (int i = 0; i < mNumCameras; ++i)
    {
        if (CViewport* const viewport = viewportMgr.getViewport(mViewportList[static_cast<std::size_t>(i)]))
        {
            viewport->setViewportInfo(getViewportInfo(i, mNumCameras));
        }
    }
}
//------------------------------------------------------------------------------------------
void CSample0Application::addCamera()
{
    if (mNumCameras >= kMaxCameras)
    {
        return;
    }

    CCameraManager&   cameraMgr   = mRenderManager->getCameraManager();
    CViewportManager& viewportMgr = mRenderManager->getViewportManager();

    // Each new camera starts from a different side of the ninja; the first one uses the
    // original sample's starting position.
    auto&       camera = cameraMgr.createCamera<CFirstPersonCamera>("RTCCam" + std::to_string(mNumCameras));
    float const angle  = math::kPi * 0.5f * static_cast<float>(mNumCameras);
    camera.setPosition(Vector3(std::sin(angle) * 500.0f, 50.0f, std::cos(angle) * 500.0f));
    camera.lookAt(Vector3(0.0f, 50.0f, 0.0f));

    TViewportHandle const viewportHandle =
        viewportMgr.createViewport(getViewportInfo(mNumCameras, mNumCameras + 1), camera.getCameraId(), true);
    if (CViewport* const viewport = viewportMgr.getViewport(viewportHandle))
    {
        viewport->setClipDistances(5.0f, 5000.0f);
    }

    mViewportList[static_cast<std::size_t>(mNumCameras)] = viewportHandle;
    ++mNumCameras;
    updateActiveViewports();
    setFocus(mNumCameras - 1);
}
//------------------------------------------------------------------------------------------
void CSample0Application::removeCamera()
{
    if (mNumCameras <= 1)
    {
        return;
    }

    CCameraManager&   cameraMgr   = mRenderManager->getCameraManager();
    CViewportManager& viewportMgr = mRenderManager->getViewportManager();

    TViewportHandle const viewportHandle = mViewportList[static_cast<std::size_t>(mNumCameras - 1)];
    if (CViewport* const viewport = viewportMgr.getViewport(viewportHandle))
    {
        cameraMgr.removeCamera(viewport->getCameraId()); // get rid of the camera
        viewportMgr.deleteViewport(viewportHandle);
        mViewportList[static_cast<std::size_t>(mNumCameras - 1)] = kInvalidViewportHandle;
        --mNumCameras;
        updateActiveViewports(); // update viewport dimensions
        setFocus(std::min(mFocusedViewport, mNumCameras - 1));
    }
}
//------------------------------------------------------------------------------------------
void CSample0Application::setFocus(int const index)
{
    mFocusedViewport              = index;
    CCameraManager&   cameraMgr   = mRenderManager->getCameraManager();
    CViewportManager& viewportMgr = mRenderManager->getViewportManager();
    for (int i = 0; i < mNumCameras; ++i)
    {
        if (CViewport const* viewport = viewportMgr.getViewport(mViewportList[static_cast<std::size_t>(i)]))
        {
            if (CGameCamera* camera = cameraMgr.getCamera(viewport->getCameraId()))
            {
                camera->setControllerId(i == index ? CControlManager::kControllerId_0
                                                   : CControlManager::kControllerId_None);
            }
        }
    }
}
//------------------------------------------------------------------------------------------
void CSample0Application::focusViewportUnderCursor()
{
    SControllerData const& ctrlData = getInputManager().getPrimaryController();
    for (int i = 0; i < mNumCameras; ++i)
    {
        int left = 0, top = 0, width = 0, height = 0;
        if (mRenderManager->getPixelRect(mViewportList[static_cast<std::size_t>(i)], left, top, width, height) &&
            ctrlData.pointerX.absolute >= left && ctrlData.pointerX.absolute < left + width &&
            ctrlData.pointerY.absolute >= top && ctrlData.pointerY.absolute < top + height)
        {
            if (i != mFocusedViewport)
            {
                setFocus(i);
            }
            return;
        }
    }
}
//------------------------------------------------------------------------------------------
void CSample0Application::drawUi()
{
    // Label each viewport with its camera and outline the one that has focus.
    ImDrawList*             draw        = ImGui::GetBackgroundDrawList();
    CViewportManager const& viewportMgr = mRenderManager->getViewportManager();
    CCameraManager const&   cameraMgr   = mRenderManager->getCameraManager();
    for (int i = 0; i < mNumCameras; ++i)
    {
        TViewportHandle const handle = mViewportList[static_cast<std::size_t>(i)];
        int                   left = 0, top = 0, width = 0, height = 0;
        CViewport const*      viewport = viewportMgr.getViewport(handle);
        if (!viewport || !mRenderManager->getPixelRect(handle, left, top, width, height))
        {
            continue;
        }
        CGameCamera const* camera  = cameraMgr.getCamera(viewport->getCameraId());
        bool const         focused = i == mFocusedViewport;

        ImVec2 const topLeft(static_cast<float>(left), static_cast<float>(top));
        ImVec2 const bottomRight(static_cast<float>(left + width), static_cast<float>(top + height));
        if (focused && mNumCameras > 1)
        {
            demo::addRectOutline(*draw, ImVec2(topLeft.x + 1, topLeft.y + 1),
                                 ImVec2(bottomRight.x - 1, bottomRight.y - 1), IM_COL32(255, 200, 80, 255), 3.0f);
        }
        Vector3 const& position = viewport->getFinalState().position;
        char           label[160];
        std::snprintf(label, sizeof(label), "%s%s   (%.0f, %.0f, %.0f)", camera ? camera->getName().c_str() : "?",
                      focused ? "  [focus]" : "", position.x, position.y, position.z);
        draw->AddRectFilled(
            ImVec2(topLeft.x + 8, topLeft.y + 8),
            ImVec2(topLeft.x + 16 + ImGui::CalcTextSize(label).x, topLeft.y + 12 + ImGui::GetFontSize()),
            IM_COL32(0, 0, 0, 150), 4.0f);
        draw->AddText(ImVec2(topLeft.x + 12, topLeft.y + 10),
                      focused ? IM_COL32(255, 210, 110, 255) : IM_COL32(230, 230, 230, 255), label);
    }

    drawStatsOverlay();
    drawControlsPanel(kControls, "Sample 0: Viewports");
}
