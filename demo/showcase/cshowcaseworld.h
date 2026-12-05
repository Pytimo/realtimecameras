#pragma once

#include "collision/ccollisionworld.h"
#include "math/quaternion.h"
#include "math/shapes.h"
#include "math/vector3.h"

#include <OgreVector.h>

#include <map>
#include <string>
#include <vector>

namespace Ogre {
class Entity;
class SceneManager;
class SceneNode;
} // namespace Ogre

namespace showcase {

/// Where everything is (metres, +Y up, -Z is "north"). Shared by the level builder, the
/// camera hints and the camera set-up so they always agree.
namespace layout {

inline rtc::Vector3 const kPlayerSpawn(0.0f, 0.0f, 12.0f);
inline constexpr float    kPlayerSpawnHeading = 3.14159265f; // facing north (-Z)
inline constexpr float    kWorldHalfSize      = 78.0f;

// Rail corridor: a long, low-walled corridor watched by a camera on a dolly track.
inline rtc::AxisAlignedBox const kCorridorInterior(rtc::Vector3(20.5f, -1.0f, 8.5f), rtc::Vector3(63.5f, 5.0f, 13.5f));
std::vector<rtc::Vector3>        railPath();

// Courtyard: a walled yard watched by a fixed security camera on a tower.
inline rtc::AxisAlignedBox const kCourtyardInterior(rtc::Vector3(-41.0f, -1.0f, 17.0f),
                                                    rtc::Vector3(-19.0f, 6.0f, 39.0f));
inline rtc::Vector3 const        kSecurityCameraMount(-40.2f, 7.4f, 17.8f);

// Arena: a ring of columns with a dance floor in the middle.
inline rtc::Vector3 const kArenaCentre(-30.0f, 0.0f, -30.0f);
inline constexpr float    kArenaRadius     = 16.0f;
inline constexpr float    kArenaColumnRing = 14.0f;
inline constexpr float    kDaisRadius      = 2.6f;

// Column garden: a grid of columns that keep getting between the camera and the player.
inline rtc::AxisAlignedBox const kGardenArea(rtc::Vector3(19.0f, -1.0f, -35.0f), rtc::Vector3(43.0f, 8.0f, -11.0f));

// The opening fly-through: where the camera goes, and what it looks at along the way.
std::vector<rtc::Vector3> introPath();
std::vector<rtc::Vector3> introLookPath();

} // namespace layout

/// Builds the showcase level: ground, paths, landmarks, the four camera zones, lighting and
/// sky. Every solid object is also registered in a simple box collision world, which the
/// player and the cameras' occlusion checks use.
class CShowcaseWorld
{
public:
    enum class EProp
    {
        SecurityCamera,
        RailCamera,
    };

    explicit CShowcaseWorld(Ogre::SceneManager& sceneManager);
    ~CShowcaseWorld();

    CShowcaseWorld(CShowcaseWorld const&)            = delete;
    CShowcaseWorld& operator=(CShowcaseWorld const&) = delete;

    void build();

    [[nodiscard]] rtc::CAabbCollisionWorld const& getCollision() const { return mCollision; }

    /// Moves one of the camera models to match the camera it represents.
    void setPropPose(EProp prop, rtc::Vector3 const& position, rtc::Quaternion const& orientation);

private:
    Ogre::Entity* addBox(std::string const& material, Ogre::Vector3 const& centre, Ogre::Vector3 const& size,
                         bool collide = true);
    Ogre::Entity* addMesh(std::string const& mesh, Ogre::Vector3 const& base, float height, float yawDegrees,
                          bool collide, std::string const& material = {});
    void          addPath(Ogre::Vector3 const& from, Ogre::Vector3 const& to, float width);
    std::string   boxMesh(Ogre::Vector3 const& size);

    void             buildEnvironment();
    void             buildPlaza();
    void             buildGarden();
    void             buildCorridor();
    void             buildCourtyard();
    void             buildArena();
    Ogre::SceneNode* buildCameraProp(std::string const& name);

    Ogre::SceneManager&                mSceneManager;
    rtc::CAabbCollisionWorld           mCollision;
    std::map<std::string, std::string> mBoxMeshes;
    int                                mPathCount = 0;
    std::map<EProp, Ogre::SceneNode*>  mProps;
};

} // namespace showcase
