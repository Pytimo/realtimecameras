#include "ogre/crendermanager.h"

#include "ogre/ogreconversions.h"

#include <OgreCamera.h>
#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreRenderQueue.h>
#include <OgreRenderWindow.h>
#include <OgreRoot.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreShaderGenerator.h>
#include <OgreTechnique.h>
#include <OgreViewport.h>

#include <climits>
#include <string>

namespace rtc {

namespace {
char const* const kBackdropMaterialName = "RTC/ViewportBackdrop";
}
//------------------------------------------------------------------------------------------
CRenderManager::CRenderManager(Ogre::SceneManager& sceneManager, Ogre::RenderWindow& renderWindow)
    : mSceneManager(sceneManager)
    , mRenderWindow(renderWindow)
    , mMaterialScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME)
{
    if (Ogre::RenderSystem const* renderSystem = Ogre::Root::getSingleton().getRenderSystem())
    {
        mClearsWholeTarget = renderSystem->getName().find("Direct3D11") != Ogre::String::npos;
    }
}
//------------------------------------------------------------------------------------------
CRenderManager::~CRenderManager()
{
    while (!mViews.empty())
    {
        destroyView(mViews.begin()->first);
    }
}
//------------------------------------------------------------------------------------------
void CRenderManager::update(float const deltaTime)
{
    removeDeletedViewports();
    mViewportManager.update(mCameraManager, &mCameraManager.getShakeManager(), deltaTime);
    for (auto& [handle, viewport] : mViewportManager.getViewportMap())
    {
        syncViewport(*viewport);
    }
    arrangeClears();
}
//------------------------------------------------------------------------------------------
void CRenderManager::removeDeletedViewports()
{
    for (TViewportHandle const handle : mViewportManager.getDeletionList())
    {
        destroyView(handle);
    }
    mViewportManager.clearDeletionList();
}
//------------------------------------------------------------------------------------------
void CRenderManager::destroyView(TViewportHandle const handle)
{
    auto const iter = mViews.find(handle);
    if (iter == mViews.end())
    {
        return;
    }
    SRenderView& view = iter->second;
    if (view.viewport)
    {
        mRenderWindow.removeViewport(view.zOrder);
    }
    if (view.backdrop)
    {
        mSceneManager.destroyManualObject(view.backdrop);
        mBackdropSlotsInUse[static_cast<std::size_t>(view.backdropSlot)] = false;
    }
    if (view.camera)
    {
        mSceneManager.destroyCamera(view.camera);
    }
    if (view.node)
    {
        mSceneManager.destroySceneNode(view.node);
    }
    mViews.erase(iter);
}
//------------------------------------------------------------------------------------------
void CRenderManager::syncViewport(CViewport& viewport)
{
    TViewportHandle const handle = viewport.getHandle();
    auto                  iter   = mViews.find(handle);

    if (!viewport.isActive() || !viewport.hasState())
    {
        // Not ready (no camera yet) or switched off: make sure nothing is on screen.
        destroyView(handle);
        return;
    }

    bool settingsChanged = viewport.checkUpdate();
    if (iter == mViews.end())
    {
        SRenderView       view;
        std::string const name = "RTC/Viewport/" + std::to_string(handle);
        view.camera            = mSceneManager.createCamera(name);
        view.camera->setAutoAspectRatio(false);
        view.node = mSceneManager.getRootSceneNode()->createChildSceneNode(name);
        view.node->attachObject(view.camera);
        iter            = mViews.emplace(handle, view).first;
        settingsChanged = true;
    }

    SRenderView& view = iter->second;
    if (view.viewport && view.zOrder != viewport.getZOrder())
    {
        // OGRE keys viewports by z-order, so changing it means re-adding the viewport.
        mRenderWindow.removeViewport(view.zOrder);
        view.viewport   = nullptr;
        settingsChanged = true;
    }
    if (!view.viewport)
    {
        SViewportInfo const& info = viewport.getViewportInfo();
        view.zOrder               = viewport.getZOrder();
        view.viewport =
            mRenderWindow.addViewport(view.camera, view.zOrder, info.left, info.top, info.width, info.height);
        view.viewport->setOverlaysEnabled(false); // the UI draws in its own full-window viewport
        view.viewport->setMaterialScheme(mMaterialScheme);
    }
    if (settingsChanged)
    {
        applySettings(viewport, view);
    }

    SCameraState const& state = viewport.getFinalState();
    view.node->setPosition(toOgre(state.position));
    view.node->setOrientation(toOgre(state.orientation));
    view.camera->setFOVy(toOgre(state.fovY));
    view.camera->setAspectRatio(getAspectRatio(handle));
}
//------------------------------------------------------------------------------------------
void CRenderManager::applySettings(CViewport const& viewport, SRenderView& view)
{
    SViewportInfo const& info = viewport.getViewportInfo();
    view.viewport->setDimensions(info.left, info.top, info.width, info.height);
    view.viewport->setBackgroundColour(toOgre(viewport.getBackgroundColour()));
    view.viewport->setSkiesEnabled(viewport.getSkiesEnabled());

    view.camera->setNearClipDistance(viewport.getNearClipDistance());
    view.camera->setFarClipDistance(viewport.getFarClipDistance());
    if (viewport.getProjection() == EProjection::Orthographic)
    {
        view.camera->setProjectionType(Ogre::PT_ORTHOGRAPHIC);
        view.camera->setOrthoWindowHeight(viewport.getOrthoWindowHeight());
    }
    else
    {
        view.camera->setProjectionType(Ogre::PT_PERSPECTIVE);
    }

    if (view.backdrop)
    {
        // Recolour: rebuilt on the next arrangeClears().
        mSceneManager.destroyManualObject(view.backdrop);
        view.backdrop                                                    = nullptr;
        mBackdropSlotsInUse[static_cast<std::size_t>(view.backdropSlot)] = false;
        view.backdropSlot                                                = -1;
    }
}
//------------------------------------------------------------------------------------------
void CRenderManager::arrangeClears()
{
    // Find the viewport drawn first (lowest z-order); only it may clear the colour buffer on
    // renderers whose clears ignore the viewport rectangle.
    TViewportHandle bottom       = kInvalidViewportHandle;
    int             lowestZOrder = INT_MAX;
    for (auto const& [handle, view] : mViews)
    {
        if (view.viewport && view.zOrder < lowestZOrder)
        {
            lowestZOrder = view.zOrder;
            bottom       = handle;
        }
    }

    for (auto& [handle, view] : mViews)
    {
        CViewport const* viewport = mViewportManager.getViewport(handle);
        if (!view.viewport || !viewport)
        {
            continue;
        }
        bool const clearColour = !mClearsWholeTarget || handle == bottom;
        view.viewport->setClearEveryFrame(true, clearColour ? Ogre::FBT_COLOUR | Ogre::FBT_DEPTH | Ogre::FBT_STENCIL
                                                            : Ogre::FBT_DEPTH | Ogre::FBT_STENCIL);
        updateBackdrop(view, *viewport, !clearColour);

        std::uint32_t mask = viewport->getVisibilityMask() & ~kBackdropVisibilityMask;
        if (view.backdrop)
        {
            mask |= 1u << (24 + view.backdropSlot);
        }
        view.viewport->setVisibilityMask(mask);
    }
}
//------------------------------------------------------------------------------------------
void CRenderManager::updateBackdrop(SRenderView& view, CViewport const& viewport, bool const needed)
{
    if (view.backdrop)
    {
        view.backdrop->setVisible(needed);
        return;
    }
    if (!needed)
    {
        return;
    }

    int slot = -1;
    for (int i = 0; i < kBackdropSlots; ++i)
    {
        if (!mBackdropSlotsInUse[static_cast<std::size_t>(i)])
        {
            slot = i;
            break;
        }
    }
    if (slot < 0)
    {
        return; // more stacked viewports than backdrop slots: they keep what is behind them
    }

    if (!mBackdropMaterial)
    {
        auto& materials   = Ogre::MaterialManager::getSingleton();
        mBackdropMaterial = materials.getByName(kBackdropMaterialName, Ogre::RGN_INTERNAL);
        if (!mBackdropMaterial)
        {
            mBackdropMaterial = materials.create(kBackdropMaterialName, Ogre::RGN_INTERNAL);
            Ogre::Pass* pass  = mBackdropMaterial->getTechnique(0)->getPass(0);
            pass->setLightingEnabled(false);
            pass->setVertexColourTracking(Ogre::TVC_DIFFUSE);
            pass->setDepthCheckEnabled(false);
            pass->setDepthWriteEnabled(false);
            pass->setCullingMode(Ogre::CULL_NONE);
            mBackdropMaterial->setReceiveShadows(false);
        }
    }

    // A full-screen quad in clip space, filled with the viewport's background colour and
    // drawn before anything else in that viewport only.
    Ogre::ColourValue const colour = toOgre(viewport.getBackgroundColour());
    Ogre::ManualObject*     quad   = mSceneManager.createManualObject();
    quad->setUseIdentityProjection(true);
    quad->setUseIdentityView(true);
    quad->begin(mBackdropMaterial, Ogre::RenderOperation::OT_TRIANGLE_STRIP);
    for (auto const& [x, y] : {std::pair{-1.0f, -1.0f}, {1.0f, -1.0f}, {-1.0f, 1.0f}, {1.0f, 1.0f}})
    {
        quad->position(x, y, 0.0f);
        quad->colour(colour);
    }
    quad->end();
    quad->setBoundingBox(Ogre::AxisAlignedBox::BOX_INFINITE);
    quad->setRenderQueueGroup(Ogre::RENDER_QUEUE_BACKGROUND);
    quad->setCastShadows(false);
    quad->setVisibilityFlags(1u << (24 + slot));
    // Identity view and projection still apply the world transform, so keep it at the origin.
    mSceneManager.getRootSceneNode()->attachObject(quad);

    mBackdropSlotsInUse[static_cast<std::size_t>(slot)] = true;
    view.backdrop                                       = quad;
    view.backdropSlot                                   = slot;
}
//------------------------------------------------------------------------------------------
Ogre::Camera* CRenderManager::getOgreCamera(TViewportHandle const handle) const
{
    auto const iter = mViews.find(handle);
    return iter != mViews.end() ? iter->second.camera : nullptr;
}
//------------------------------------------------------------------------------------------
Ogre::Viewport* CRenderManager::getOgreViewport(TViewportHandle const handle) const
{
    auto const iter = mViews.find(handle);
    return iter != mViews.end() ? iter->second.viewport : nullptr;
}
//------------------------------------------------------------------------------------------
float CRenderManager::getAspectRatio(TViewportHandle const handle) const
{
    if (CViewport const* viewport = mViewportManager.getViewport(handle))
    {
        if (auto const override = viewport->getAspectRatioOverride())
        {
            return *override;
        }
    }
    if (Ogre::Viewport const* ogreViewport = getOgreViewport(handle))
    {
        if (ogreViewport->getActualHeight() > 0)
        {
            return static_cast<float>(ogreViewport->getActualWidth()) /
                   static_cast<float>(ogreViewport->getActualHeight());
        }
    }
    return 16.0f / 9.0f;
}
//------------------------------------------------------------------------------------------
bool CRenderManager::getPixelRect(TViewportHandle const handle, int& left, int& top, int& width, int& height) const
{
    Ogre::Viewport const* viewport = getOgreViewport(handle);
    if (!viewport)
    {
        return false;
    }
    left   = viewport->getActualLeft();
    top    = viewport->getActualTop();
    width  = viewport->getActualWidth();
    height = viewport->getActualHeight();
    return true;
}

} // namespace rtc
