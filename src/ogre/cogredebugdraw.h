#pragma once

#include "debug/idebugdraw.h"

#include <OgreColourValue.h>
#include <OgreMaterial.h>
#include <OgreVector.h>

#include <cstdint>
#include <vector>

namespace Ogre {
class ManualObject;
class SceneManager;
class SceneNode;
} // namespace Ogre

namespace rtc {

/// Renders IDebugDraw lines with an OGRE ManualObject, rebuilt every frame.
///
/// The lines carry their own visibility flag, so a viewport can show or hide them through
/// its visibility mask (e.g. visible in a director view, hidden in the gameplay view).
class COgreDebugDraw final : public IDebugDraw
{
public:
    /// Visibility flag used by debug geometry by default.
    static constexpr std::uint32_t kVisibilityFlag = 1u << 30;

    explicit COgreDebugDraw(Ogre::SceneManager& sceneManager, std::uint32_t visibilityFlags = kVisibilityFlag);
    ~COgreDebugDraw() override;

    COgreDebugDraw(COgreDebugDraw const&)            = delete;
    COgreDebugDraw& operator=(COgreDebugDraw const&) = delete;

    void line(Vector3 const& from, Vector3 const& to, ColourValue const& colour) override;

    /// Discards the previous frame's lines.
    void begin();
    /// Uploads the lines queued since begin().
    void end();

    /// Lines drawn through walls (true) or depth-tested against the scene (false).
    void setAlwaysOnTop(bool alwaysOnTop);

private:
    struct SVertex
    {
        Ogre::Vector3     position;
        Ogre::ColourValue colour;
    };

    Ogre::SceneManager&  mSceneManager;
    Ogre::ManualObject*  mObject = nullptr;
    Ogre::SceneNode*     mNode   = nullptr;
    Ogre::MaterialPtr    mMaterial;
    std::vector<SVertex> mVertices;
};

} // namespace rtc
