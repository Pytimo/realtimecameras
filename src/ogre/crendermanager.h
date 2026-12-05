#pragma once

#include "camera/ccameramanager.h"
#include "types/rtc_types.h"
#include "viewport/cviewportmanager.h"

#include <OgreMaterial.h>
#include <OgreString.h>

#include <array>
#include <cstdint>
#include <map>

namespace Ogre {
class Camera;
class ManualObject;
class RenderWindow;
class SceneManager;
class SceneNode;
class Viewport;
} // namespace Ogre

namespace rtc {

/// Connects the camera system to OGRE: this is the only class that turns camera system
/// output into OGRE render state.
///
/// Owns the camera and viewport managers. Each frame it evaluates the logical viewports
/// (hand-overs, transitions, shake) and mirrors them onto OGRE viewports, each with its own
/// render camera. Camera behaviours never touch OGRE scene objects.
///
/// Visibility flag bits 24-29 are reserved for viewport backdrops (see below).
class CRenderManager
{
public:
    /// Visibility bits reserved for the per-viewport backdrops.
    static constexpr std::uint32_t kBackdropVisibilityMask = 0x3Fu << 24;

    CRenderManager(Ogre::SceneManager& sceneManager, Ogre::RenderWindow& renderWindow);
    ~CRenderManager();

    CRenderManager(CRenderManager const&)            = delete;
    CRenderManager& operator=(CRenderManager const&) = delete;

    /// Evaluates the viewports and applies them to OGRE. Call after the cameras have updated.
    void update(float deltaTime);

    [[nodiscard]] CCameraManager&         getCameraManager() { return mCameraManager; }
    [[nodiscard]] CCameraManager const&   getCameraManager() const { return mCameraManager; }
    [[nodiscard]] CViewportManager&       getViewportManager() { return mViewportManager; }
    [[nodiscard]] CViewportManager const& getViewportManager() const { return mViewportManager; }

    [[nodiscard]] Ogre::Camera*   getOgreCamera(TViewportHandle handle) const;
    [[nodiscard]] Ogre::Viewport* getOgreViewport(TViewportHandle handle) const;

    /// The aspect ratio a viewport renders with: its override, or its pixel width / height.
    [[nodiscard]] float getAspectRatio(TViewportHandle handle) const;

    /// A viewport's rectangle in window pixels. Returns false if it isn't on screen.
    bool getPixelRect(TViewportHandle handle, int& left, int& top, int& width, int& height) const;

    /// The material scheme new viewports use (defaults to the RT Shader System's scheme).
    void setMaterialScheme(Ogre::String const& scheme) { mMaterialScheme = scheme; }

private:
    static constexpr int kBackdropSlots = 6;

    struct SRenderView
    {
        Ogre::Viewport*     viewport     = nullptr;
        Ogre::Camera*       camera       = nullptr;
        Ogre::SceneNode*    node         = nullptr;
        Ogre::ManualObject* backdrop     = nullptr;
        int                 backdropSlot = -1;
        int                 zOrder       = 0;
    };

    void removeDeletedViewports();
    void syncViewport(CViewport& viewport);
    void applySettings(CViewport const& viewport, SRenderView& view);
    void destroyView(TViewportHandle handle);
    void arrangeClears();
    void updateBackdrop(SRenderView& view, CViewport const& viewport, bool needed);

    Ogre::SceneManager& mSceneManager;
    Ogre::RenderWindow& mRenderWindow;
    CCameraManager      mCameraManager;
    CViewportManager    mViewportManager;

    std::map<TViewportHandle, SRenderView> mViews;
    Ogre::String                           mMaterialScheme;

    // Some renderers (OGRE's Direct3D 11) clear the whole window when any viewport clears,
    // which would erase every viewport drawn before it. There, only the bottom viewport
    // clears colour; the others clear depth and paint their background with a backdrop.
    bool                             mClearsWholeTarget = false;
    std::array<bool, kBackdropSlots> mBackdropSlotsInUse{};
    Ogre::MaterialPtr                mBackdropMaterial;
};

} // namespace rtc
