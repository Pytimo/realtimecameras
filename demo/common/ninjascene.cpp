#include "ninjascene.h"

#include <OgreEntity.h>
#include <OgreLight.h>
#include <OgreMeshManager.h>
#include <OgrePlane.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>

namespace rtc::demo {

void createNinjaScene(Ogre::SceneManager& sceneManager)
{
    using namespace Ogre;

    // The original scene used no ambient light at all; a little keeps unlit areas readable.
    sceneManager.setAmbientLight(ColourValue(0.12f, 0.12f, 0.14f));
    // The book used additive stencil shadows. OGRE 14's shader-based renderers can't draw that
    // combination through the RT Shader System, so the port uses texture shadows.
    sceneManager.setShadowTechnique(SHADOWTYPE_TEXTURE_MODULATIVE);
    sceneManager.setShadowColour(ColourValue(0.35f, 0.35f, 0.4f));
    sceneManager.setShadowTextureSize(2048);

    SceneNode* root = sceneManager.getRootSceneNode();

    Entity* ninja = sceneManager.createEntity("Ninja", "ninja.mesh");
    ninja->setCastShadows(true);
    root->createChildSceneNode()->attachObject(ninja);

    Plane const plane(Vector3::UNIT_Y, 0);
    MeshManager::getSingleton().createPlane("ground", RGN_DEFAULT, plane, 1500, 1500, 20, 20, true, 1, 5, 5,
                                            Vector3::UNIT_Z);
    Entity* ground = sceneManager.createEntity("GroundEntity", "ground");
    ground->setMaterialName("Examples/Rockwall");
    ground->setCastShadows(false);
    root->createChildSceneNode()->attachObject(ground);

    // Lights are positioned through scene nodes in OGRE 14.
    Light* red = sceneManager.createLight("Light1", Light::LT_POINT);
    red->setDiffuseColour(1.0f, 0.0f, 0.0f);
    red->setSpecularColour(1.0f, 0.0f, 0.0f);
    root->createChildSceneNode(Vector3(0, 150, 250))->attachObject(red);

    Light* yellow = sceneManager.createLight("Light3", Light::LT_DIRECTIONAL);
    yellow->setDiffuseColour(ColourValue(0.25f, 0.25f, 0.0f));
    yellow->setSpecularColour(ColourValue(0.25f, 0.25f, 0.0f));
    SceneNode* yellowNode = root->createChildSceneNode();
    yellowNode->attachObject(yellow);
    yellowNode->setDirection(Vector3(0, -1, 1), Node::TS_WORLD);

    Light* blue = sceneManager.createLight("Light2", Light::LT_SPOTLIGHT);
    blue->setDiffuseColour(0.0f, 0.0f, 1.0f);
    blue->setSpecularColour(0.0f, 0.0f, 1.0f);
    blue->setSpotlightRange(Degree(35), Degree(50));
    SceneNode* blueNode = root->createChildSceneNode(Vector3(300, 300, 0));
    blueNode->attachObject(blue);
    blueNode->setDirection(Vector3(-1, -1, 0), Node::TS_WORLD);
}

} // namespace rtc::demo
