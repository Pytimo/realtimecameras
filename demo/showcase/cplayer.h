#pragma once

#include "game/cactor.h"

#include "math/vector3.h"

#include <array>

namespace Ogre {
class AnimationState;
class Entity;
class SceneManager;
class SceneNode;
} // namespace Ogre

namespace rtc {
class CAabbCollisionWorld;
}

namespace showcase {

struct SPlayerInput
{
    /// Desired movement direction in world space (y ignored); length 0..1.
    rtc::Vector3 move   = rtc::Vector3::ZERO;
    bool         run    = false;
    bool         jump   = false;
    bool         action = false;
};

/// The player character: Sinbad from the OGRE samples, with walking, running, jumping, a
/// ground-pound attack and a dance. Game state lives in a CActor, which is what the cameras
/// follow.
class CPlayer
{
public:
    CPlayer(Ogre::SceneManager& sceneManager, rtc::CAabbCollisionWorld const& world);
    ~CPlayer();

    CPlayer(CPlayer const&)            = delete;
    CPlayer& operator=(CPlayer const&) = delete;

    void spawn(rtc::Vector3 const& position, float heading);
    void update(SPlayerInput const& input, float deltaTime);

    /// When standing still on the dance floor, the player dances.
    void setOnDanceFloor(bool const onDanceFloor) { mOnDanceFloor = onDanceFloor; }

    [[nodiscard]] rtc::CActor const& getActor() const { return mActor; }
    [[nodiscard]] bool               isDancing() const { return mDancing; }
    /// Downward speed of a landing that happened this frame, or 0.
    [[nodiscard]] float getLandingImpact() const { return mLandingImpact; }
    /// True on the frame the ground-pound hits the ground.
    [[nodiscard]] bool didStomp() const { return mStomped; }

private:
    enum EAnim
    {
        kAnim_IdleBase,
        kAnim_IdleTop,
        kAnim_RunBase,
        kAnim_RunTop,
        kAnim_JumpStart,
        kAnim_JumpLoop,
        kAnim_JumpEnd,
        kAnim_Dance,
        kAnim_Slice,
        kAnimCount,
    };

    void updateMovement(SPlayerInput const& input, float deltaTime);
    void updateAnimation(float deltaTime);
    void play(EAnim anim, bool restart = false);

    Ogre::SceneManager&             mSceneManager;
    rtc::CAabbCollisionWorld const& mWorld;
    rtc::CActor                     mActor{"Player"};

    Ogre::SceneNode*             mNode      = nullptr;
    Ogre::SceneNode*             mModelNode = nullptr;
    Ogre::Entity*                mBody      = nullptr;
    std::array<Ogre::Entity*, 2> mSwords{};

    std::array<Ogre::AnimationState*, kAnimCount> mAnims{};
    std::array<float, kAnimCount>                 mTargetWeights{};

    rtc::Vector3 mHorizontalVelocity = rtc::Vector3::ZERO;
    float        mVerticalVelocity   = 0.0f;
    float        mHeading            = 0.0f;
    bool         mGrounded           = true;
    bool         mOnDanceFloor       = false;
    bool         mDancing            = false;
    float        mIdleTime           = 0.0f;
    float        mLandTimer          = 0.0f;
    float        mSliceTimer         = -1.0f;
    bool         mStompPending       = false;
    bool         mStomped            = false;
    float        mLandingImpact      = 0.0f;
};

} // namespace showcase
