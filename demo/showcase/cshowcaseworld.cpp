#include "cshowcaseworld.h"

#include "ogre/ogreconversions.h"

#include <OgreEntity.h>
#include <OgreLight.h>
#include <OgreManualObject.h>
#include <OgreMesh.h>
#include <OgreMeshManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreShadowCameraSetupFocused.h>

#include <array>
#include <cmath>
#include <cstdio>

namespace showcase {

namespace layout {

std::vector<rtc::Vector3> railPath()
{
    // Runs alongside the corridor's south wall, high enough to see over it.
    return {
        rtc::Vector3(14.0f, 9.0f, 25.0f), rtc::Vector3(28.0f, 8.0f, 23.5f), rtc::Vector3(42.0f, 9.5f, 24.5f),
        rtc::Vector3(56.0f, 8.0f, 23.5f), rtc::Vector3(70.0f, 9.0f, 25.0f),
    };
}

std::vector<rtc::Vector3> introPath()
{
    return {
        rtc::Vector3(-70.0f, 34.0f, 70.0f),  rtc::Vector3(-20.0f, 26.0f, 62.0f), rtc::Vector3(40.0f, 20.0f, 50.0f),
        rtc::Vector3(75.0f, 16.0f, 10.0f),   rtc::Vector3(55.0f, 14.0f, -45.0f), rtc::Vector3(0.0f, 13.0f, -55.0f),
        rtc::Vector3(-50.0f, 12.0f, -10.0f), rtc::Vector3(-20.0f, 8.0f, 22.0f),  rtc::Vector3(2.0f, 4.5f, 21.0f),
    };
}

std::vector<rtc::Vector3> introLookPath()
{
    return {
        rtc::Vector3(0.0f, 0.0f, 0.0f),     rtc::Vector3(-30.0f, 2.0f, 28.0f), rtc::Vector3(40.0f, 1.0f, 11.0f),
        rtc::Vector3(55.0f, 1.0f, 11.0f),   rtc::Vector3(31.0f, 2.0f, -22.0f), rtc::Vector3(-2.0f, 4.0f, -26.0f),
        rtc::Vector3(-30.0f, 1.0f, -30.0f), rtc::Vector3(-10.0f, 1.0f, 18.0f), rtc::Vector3(0.0f, 1.5f, 9.0f),
    };
}

} // namespace layout

//------------------------------------------------------------------------------------------
CShowcaseWorld::CShowcaseWorld(Ogre::SceneManager& sceneManager)
    : mSceneManager(sceneManager)
{
}
//------------------------------------------------------------------------------------------
CShowcaseWorld::~CShowcaseWorld() = default;
//------------------------------------------------------------------------------------------
void CShowcaseWorld::build()
{
    buildEnvironment();
    buildPlaza();
    buildGarden();
    buildCorridor();
    buildCourtyard();
    buildArena();
    mProps[EProp::SecurityCamera] = buildCameraProp("SecurityCamera");
    mProps[EProp::RailCamera]     = buildCameraProp("RailCamera");
}
//------------------------------------------------------------------------------------------
std::string CShowcaseWorld::boxMesh(Ogre::Vector3 const& size)
{
    char key[96];
    std::snprintf(key, sizeof(key), "RTC/Box/%.2fx%.2fx%.2f", size.x, size.y, size.z);
    if (auto const iter = mBoxMeshes.find(key); iter != mBoxMeshes.end())
    {
        return iter->second;
    }

    // A box whose texture coordinates are in world units (one repeat every two metres), so
    // long walls tile their texture instead of stretching it.
    float constexpr uvPerMetre = 0.5f;
    struct SFace
    {
        Ogre::Vector3 normal, u, v;
    };
    std::array<SFace, 6> const faces{{
        {Ogre::Vector3::UNIT_X, Ogre::Vector3::NEGATIVE_UNIT_Z, Ogre::Vector3::UNIT_Y},
        {Ogre::Vector3::NEGATIVE_UNIT_X, Ogre::Vector3::UNIT_Z, Ogre::Vector3::UNIT_Y},
        {Ogre::Vector3::UNIT_Y, Ogre::Vector3::UNIT_X, Ogre::Vector3::NEGATIVE_UNIT_Z},
        {Ogre::Vector3::NEGATIVE_UNIT_Y, Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Z},
        {Ogre::Vector3::UNIT_Z, Ogre::Vector3::UNIT_X, Ogre::Vector3::UNIT_Y},
        {Ogre::Vector3::NEGATIVE_UNIT_Z, Ogre::Vector3::NEGATIVE_UNIT_X, Ogre::Vector3::UNIT_Y},
    }};
    Ogre::Vector3 const        half   = size * 0.5f;
    auto                       extent = [&half](Ogre::Vector3 const& axis) {
        return std::abs(axis.x) * half.x + std::abs(axis.y) * half.y + std::abs(axis.z) * half.z;
    };

    Ogre::ManualObject* builder = mSceneManager.createManualObject();
    builder->begin("BaseWhite", Ogre::RenderOperation::OT_TRIANGLE_LIST);
    Ogre::uint32 vertex = 0;
    for (SFace const& face : faces)
    {
        float const                                  en = extent(face.normal);
        float const                                  eu = extent(face.u);
        float const                                  ev = extent(face.v);
        std::array<std::pair<float, float>, 4> const corners{
            {{-1.0f, -1.0f}, {1.0f, -1.0f}, {1.0f, 1.0f}, {-1.0f, 1.0f}}};
        for (auto const& [su, sv] : corners)
        {
            builder->position(face.normal * en + face.u * (su * eu) + face.v * (sv * ev));
            builder->normal(face.normal);
            builder->textureCoord((su + 1.0f) * eu * uvPerMetre, (1.0f - sv) * ev * uvPerMetre);
        }
        builder->triangle(vertex, vertex + 1, vertex + 2);
        builder->triangle(vertex, vertex + 2, vertex + 3);
        vertex += 4;
    }
    builder->end();
    builder->convertToMesh(key);
    mSceneManager.destroyManualObject(builder);

    mBoxMeshes.emplace(key, key);
    return key;
}
//------------------------------------------------------------------------------------------
Ogre::Entity* CShowcaseWorld::addBox(std::string const& material, Ogre::Vector3 const& centre,
                                     Ogre::Vector3 const& size, bool const collide)
{
    Ogre::Entity* entity = mSceneManager.createEntity(boxMesh(size));
    entity->setMaterialName(material);
    mSceneManager.getRootSceneNode()->createChildSceneNode(centre)->attachObject(entity);
    if (collide)
    {
        mCollision.addBox(rtc::fromOgre(Ogre::AxisAlignedBox(centre - size * 0.5f, centre + size * 0.5f)));
    }
    return entity;
}
//------------------------------------------------------------------------------------------
Ogre::Entity* CShowcaseWorld::addMesh(std::string const& mesh, Ogre::Vector3 const& base, float const height,
                                      float const yawDegrees, bool const collide, std::string const& material)
{
    Ogre::Entity* entity = mSceneManager.createEntity(mesh);
    if (!material.empty())
    {
        entity->setMaterialName(material);
    }

    Ogre::AxisAlignedBox const bounds = entity->getMesh()->getBounds();
    float const                scale  = height / bounds.getSize().y;
    Ogre::Quaternion const     yaw(Ogre::Degree(yawDegrees), Ogre::Vector3::UNIT_Y);
    // Stand the mesh on the ground, centred horizontally on `base`.
    Ogre::Vector3 const anchor(bounds.getCenter().x, bounds.getMinimum().y, bounds.getCenter().z);

    Ogre::SceneNode* node = mSceneManager.getRootSceneNode()->createChildSceneNode();
    node->attachObject(entity);
    node->setScale(Ogre::Vector3(scale));
    node->setOrientation(yaw);
    node->setPosition(base - yaw * (anchor * scale));

    if (collide)
    {
        Ogre::AxisAlignedBox world;
        for (Ogre::Vector3 const& corner : bounds.getAllCorners())
        {
            world.merge(node->getPosition() + yaw * (corner * scale));
        }
        mCollision.addBox(rtc::fromOgre(world));
    }
    return entity;
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::addPath(Ogre::Vector3 const& from, Ogre::Vector3 const& to, float const width)
{
    Ogre::Vector3 const delta  = to - from;
    float const         length = delta.length();
    std::string const   name   = "RTC/Path/" + std::to_string(mPathCount++);
    Ogre::MeshManager::getSingleton().createPlane(name, Ogre::RGN_DEFAULT, Ogre::Plane(Ogre::Vector3::UNIT_Y, 0.0f),
                                                  width, length, 1, 8, true, 1, width / 3.0f, length / 3.0f,
                                                  Ogre::Vector3::UNIT_Z);
    Ogre::Entity* entity = mSceneManager.createEntity(name);
    entity->setMaterialName("RTC/Path");
    entity->setCastShadows(false);

    Ogre::SceneNode* node =
        mSceneManager.getRootSceneNode()->createChildSceneNode((from + to) * 0.5f + Ogre::Vector3(0.0f, 0.02f, 0.0f));
    node->setOrientation(Ogre::Quaternion(Ogre::Radian(std::atan2(delta.x, delta.z)), Ogre::Vector3::UNIT_Y));
    node->attachObject(entity);
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildEnvironment()
{
    using namespace Ogre;

    mSceneManager.setSkyBox(true, "Examples/CloudyNoonSkyBox", 300.0f);
    mSceneManager.setAmbientLight(ColourValue(0.42f, 0.44f, 0.5f));

    mSceneManager.setShadowTechnique(SHADOWTYPE_TEXTURE_MODULATIVE);
    mSceneManager.setShadowColour(ColourValue(0.58f, 0.6f, 0.66f));
    mSceneManager.setShadowTextureSize(2048);
    mSceneManager.setShadowFarDistance(60.0f);
    mSceneManager.setShadowCameraSetup(std::make_shared<FocusedShadowCameraSetup>());

    Light* sun = mSceneManager.createLight("Sun", Light::LT_DIRECTIONAL);
    sun->setDiffuseColour(ColourValue(1.0f, 0.95f, 0.84f));
    sun->setSpecularColour(ColourValue(0.35f, 0.35f, 0.3f));
    SceneNode* sunNode = mSceneManager.getRootSceneNode()->createChildSceneNode();
    sunNode->attachObject(sun);
    sunNode->setDirection(Vector3(-0.45f, -1.0f, -0.3f).normalisedCopy(), Node::TS_WORLD);

    float const size = layout::kWorldHalfSize * 2.0f;
    MeshManager::getSingleton().createPlane("RTC/Ground", RGN_DEFAULT, Plane(Vector3::UNIT_Y, 0.0f), size, size, 32, 32,
                                            true, 1, size / 4.0f, size / 4.0f, Vector3::UNIT_Z);
    Entity* ground = mSceneManager.createEntity("RTC/Ground");
    ground->setMaterialName("RTC/Ground");
    ground->setCastShadows(false);
    mSceneManager.getRootSceneNode()->createChildSceneNode()->attachObject(ground);

    // Paths from the plaza to each zone.
    addPath(Vector3(0, 0, 4), Vector3(19, 0, -10), 3.0f);
    addPath(Vector3(0, 0, 8), Vector3(18, 0, 11), 3.0f);
    addPath(Vector3(-2, 0, 10), Vector3(-18, 0, 28), 3.0f);
    addPath(Vector3(-2, 0, 2), Vector3(-19.4f, 0, -15.4f), 3.0f);
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildPlaza()
{
    using Ogre::Vector3;
    addMesh("tudorhouse.mesh", Vector3(-4.0f, 0.0f, -27.0f), 9.0f, 0.0f, true);

    addMesh("Barrel.mesh", Vector3(7.0f, 0.0f, -6.0f), 1.1f, 0.0f, true);
    addMesh("Barrel.mesh", Vector3(8.2f, 0.0f, -5.2f), 1.1f, 40.0f, true);
    addMesh("Barrel.mesh", Vector3(7.5f, 0.0f, -4.0f), 1.1f, 75.0f, true);

    addBox("RTC/Crate", Vector3(-10.0f, 0.65f, 2.0f), Vector3(1.3f), true);
    addBox("RTC/Crate", Vector3(-10.0f, 1.95f, 2.0f), Vector3(1.3f), true);
    addBox("RTC/Crate", Vector3(-8.6f, 0.65f, 2.4f), Vector3(1.3f), true);
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildGarden()
{
    for (float const x : {22.0f, 28.0f, 34.0f, 40.0f})
    {
        for (float const z : {-14.0f, -20.0f, -26.0f, -32.0f})
        {
            addMesh("column.mesh", Ogre::Vector3(x, 0.0f, z), 6.5f, 0.0f, true, "RTC/Marble");
        }
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildCorridor()
{
    using Ogre::Vector3;
    float constexpr wallHeight = 2.2f;
    addBox("RTC/Wall", Vector3(42.0f, wallHeight * 0.5f, 8.2f), Vector3(44.0f, wallHeight, 0.6f));
    addBox("RTC/Wall", Vector3(42.0f, wallHeight * 0.5f, 13.8f), Vector3(44.0f, wallHeight, 0.6f));

    // Crates along the walls, leaving the middle of the corridor clear.
    addBox("RTC/Crate", Vector3(34.0f, 0.6f, 9.2f), Vector3(1.2f));
    addBox("RTC/Crate", Vector3(48.0f, 0.6f, 12.8f), Vector3(1.2f));
    addBox("RTC/Crate", Vector3(49.3f, 0.6f, 12.8f), Vector3(1.2f));

    // The dolly track's supports.
    for (rtc::Vector3 const& point : layout::railPath())
    {
        addBox("RTC/CameraBody", Vector3(point.x, (point.y - 0.6f) * 0.5f, point.z + 0.6f),
               Vector3(0.25f, point.y - 0.6f, 0.25f), false);
    }
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildCourtyard()
{
    using Ogre::Vector3;
    float constexpr h = 3.2f;
    float constexpr t = 0.6f;
    // North, south and west walls, and the east wall either side of the gate.
    addBox("RTC/Wall", Vector3(-30.0f, h * 0.5f, 16.7f), Vector3(23.2f, h, t));
    addBox("RTC/Wall", Vector3(-30.0f, h * 0.5f, 39.3f), Vector3(23.2f, h, t));
    addBox("RTC/Wall", Vector3(-41.3f, h * 0.5f, 28.0f), Vector3(t, h, 23.2f));
    addBox("RTC/Wall", Vector3(-18.7f, h * 0.5f, 20.95f), Vector3(t, h, 9.1f));
    addBox("RTC/Wall", Vector3(-18.7f, h * 0.5f, 35.05f), Vector3(t, h, 9.1f));

    // The security camera's tower, just outside the north-west corner.
    addBox("RTC/Tower", Vector3(-42.8f, 4.5f, 15.2f), Vector3(2.4f, 9.0f, 2.4f));
    // Its arm, reaching out to the camera mount.
    addBox("RTC/CameraBody", Vector3(-40.9f, 7.75f, 16.5f), Vector3(1.4f, 0.15f, 0.15f), false);
    addBox("RTC/CameraBody", Vector3(-40.2f, 7.75f, 17.1f), Vector3(0.15f, 0.15f, 1.4f), false);

    addBox("RTC/Crate", Vector3(-24.0f, 0.75f, 35.0f), Vector3(1.5f));
    addBox("RTC/Crate", Vector3(-25.4f, 0.6f, 35.6f), Vector3(1.2f));
    addMesh("Barrel.mesh", Vector3(-37.0f, 0.0f, 36.0f), 1.1f, 0.0f, true);
    addMesh("Barrel.mesh", Vector3(-37.5f, 0.0f, 20.0f), 1.1f, 30.0f, true);
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::buildArena()
{
    using Ogre::Vector3;
    for (int i = 0; i < 10; ++i)
    {
        float const   angle = Ogre::Math::TWO_PI * static_cast<float>(i) / 10.0f;
        Vector3 const base  = rtc::toOgre(layout::kArenaCentre) +
                             Vector3(std::cos(angle), 0.0f, std::sin(angle)) * layout::kArenaColumnRing;
        addMesh("column.mesh", base, 6.5f, 0.0f, true, "RTC/Marble");
    }
    // The dance floor: flat enough to walk onto.
    addBox("RTC/Stone", rtc::toOgre(layout::kArenaCentre) + Vector3(0.0f, 0.04f, 0.0f), Vector3(5.2f, 0.08f, 5.2f),
           false);
}
//------------------------------------------------------------------------------------------
Ogre::SceneNode* CShowcaseWorld::buildCameraProp(std::string const& name)
{
    using Ogre::Vector3;
    Ogre::SceneNode* node = mSceneManager.getRootSceneNode()->createChildSceneNode("RTC/Prop/" + name);

    auto part = [&](char const* material, Vector3 const& offset, Vector3 const& size) {
        Ogre::Entity* entity = mSceneManager.createEntity(boxMesh(size));
        entity->setMaterialName(material);
        entity->setCastShadows(false);
        node->createChildSceneNode(offset)->attachObject(entity);
    };
    // A camera body facing -Z, a lens, and a red "recording" lamp.
    part("RTC/CameraBody", Vector3(0.0f, 0.0f, 0.0f), Vector3(0.4f, 0.32f, 0.62f));
    part("RTC/CameraBody", Vector3(0.0f, 0.0f, -0.36f), Vector3(0.2f, 0.2f, 0.12f));
    part("RTC/CameraLamp", Vector3(0.13f, 0.11f, -0.31f), Vector3(0.06f));
    return node;
}
//------------------------------------------------------------------------------------------
void CShowcaseWorld::setPropPose(EProp const prop, rtc::Vector3 const& position, rtc::Quaternion const& orientation)
{
    if (auto const iter = mProps.find(prop); iter != mProps.end())
    {
        // Sit just behind the camera position so a view through that camera never sees its own model.
        iter->second->setPosition(rtc::toOgre(position + orientation * rtc::Vector3(0.0f, 0.0f, 0.55f)));
        iter->second->setOrientation(rtc::toOgre(orientation));
    }
}

} // namespace showcase
