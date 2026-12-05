#include "ogre/cogredebugdraw.h"

#include "ogre/ogreconversions.h"

#include <OgreManualObject.h>
#include <OgreMaterialManager.h>
#include <OgrePass.h>
#include <OgreRenderQueue.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreTechnique.h>

namespace rtc {

namespace {
char const* const kMaterialName = "RTC/DebugLines";
}
//------------------------------------------------------------------------------------------
COgreDebugDraw::COgreDebugDraw(Ogre::SceneManager& sceneManager, std::uint32_t const visibilityFlags)
    : mSceneManager(sceneManager)
{
    auto& materials = Ogre::MaterialManager::getSingleton();
    mMaterial       = materials.getByName(kMaterialName, Ogre::RGN_INTERNAL);
    if (!mMaterial)
    {
        mMaterial = materials.create(kMaterialName, Ogre::RGN_INTERNAL);
        Ogre::Pass* pass = mMaterial->getTechnique(0)->getPass(0);
        pass->setLightingEnabled(false);
        pass->setVertexColourTracking(Ogre::TVC_DIFFUSE);
        mMaterial->setReceiveShadows(false);
    }
    setAlwaysOnTop(true);

    mObject = mSceneManager.createManualObject("RTC/DebugDraw");
    mObject->setDynamic(true);
    mObject->setCastShadows(false);
    mObject->setVisibilityFlags(visibilityFlags);
    mObject->setRenderQueueGroup(Ogre::RENDER_QUEUE_OVERLAY - 1);
    mNode = mSceneManager.getRootSceneNode()->createChildSceneNode("RTC/DebugDraw");
    mNode->attachObject(mObject);
}
//------------------------------------------------------------------------------------------
COgreDebugDraw::~COgreDebugDraw()
{
    mSceneManager.destroyManualObject(mObject);
    mSceneManager.destroySceneNode(mNode);
}
//------------------------------------------------------------------------------------------
void COgreDebugDraw::setAlwaysOnTop(bool const alwaysOnTop)
{
    Ogre::Pass* pass = mMaterial->getTechnique(0)->getPass(0);
    pass->setDepthCheckEnabled(!alwaysOnTop);
    pass->setDepthWriteEnabled(false);
}
//------------------------------------------------------------------------------------------
void COgreDebugDraw::line(Vector3 const& from, Vector3 const& to, ColourValue const& colour)
{
    mVertices.push_back({toOgre(from), toOgre(colour)});
    mVertices.push_back({toOgre(to), toOgre(colour)});
}
//------------------------------------------------------------------------------------------
void COgreDebugDraw::begin()
{
    mVertices.clear();
}
//------------------------------------------------------------------------------------------
void COgreDebugDraw::end()
{
    mObject->clear();
    if (mVertices.empty())
    {
        return;
    }
    mObject->estimateVertexCount(static_cast<Ogre::uint32>(mVertices.size()));
    mObject->begin(mMaterial, Ogre::RenderOperation::OT_LINE_LIST);
    for (SVertex const& vertex : mVertices)
    {
        mObject->position(vertex.position);
        mObject->colour(vertex.colour);
    }
    mObject->end();
}

} // namespace rtc
