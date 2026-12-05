#include "cplayer.h"

#include "collision/ccollisionworld.h"
#include "cshowcaseworld.h"
#include "math/rtc_math.h"
#include "ogre/ogreconversions.h"

#include <OgreAnimationState.h>
#include <OgreEntity.h>
#include <OgreMesh.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>
#include <OgreSkeletonInstance.h>

#include <algorithm>
#include <cmath>

namespace showcase {

namespace {

constexpr float kHeight     = 1.8f;
constexpr float kRadius     = 0.45f;
constexpr float kWalkSpeed  = 4.5f;
constexpr float kRunSpeed   = 8.5f;
constexpr float kJumpSpeed  = 7.5f;
constexpr float kGravity    = 22.0f;
constexpr float kTurnRate   = 12.0f;
constexpr float kFadeSpeed  = 8.0f;
constexpr float kStompPoint = 0.45f; // fraction of the slice animation where the blade lands

constexpr char const* kAnimNames[] = {
    "IdleBase", "IdleTop", "RunBase", "RunTop", "JumpStart", "JumpLoop", "JumpEnd", "Dance", "SliceVertical",
};

} // namespace
//------------------------------------------------------------------------------------------
CPlayer::CPlayer(Ogre::SceneManager& sceneManager, rtc::CAabbCollisionWorld const& world)
    : mSceneManager(sceneManager)
    , mWorld(world)
{
    mBody      = mSceneManager.createEntity("Sinbad", "Sinbad.mesh");
    mNode      = mSceneManager.getRootSceneNode()->createChildSceneNode("Player");
    mModelNode = mNode->createChildSceneNode("Player/Model");
    mModelNode->attachObject(mBody);

    // Scale the model to the player's height and stand it on the actor's position.
    Ogre::AxisAlignedBox const bounds = mBody->getMesh()->getBounds();
    float const                scale  = kHeight / bounds.getSize().y;
    mModelNode->setScale(Ogre::Vector3(scale));
    mModelNode->setPosition(0.0f, -bounds.getMinimum().y * scale, 0.0f);

    for (std::size_t i = 0; i < mSwords.size(); ++i)
    {
        mSwords[i] = mSceneManager.createEntity("Sword.mesh");
        mBody->attachObjectToBone(i == 0 ? "Sheath.L" : "Sheath.R", mSwords[i]);
    }

    mBody->getSkeleton()->setBlendMode(Ogre::ANIMBLEND_CUMULATIVE);
    for (int i = 0; i < kAnimCount; ++i)
    {
        mAnims[i] = mBody->getAnimationState(kAnimNames[i]);
        mAnims[i]->setLoop(i != kAnim_JumpStart && i != kAnim_JumpEnd && i != kAnim_Slice);
        mAnims[i]->setEnabled(false);
        mAnims[i]->setWeight(0.0f);
    }

    mActor.setHeight(kHeight);
    mActor.setRadius(kRadius);
}
//------------------------------------------------------------------------------------------
CPlayer::~CPlayer()
{
    mBody->detachAllObjectsFromBone();
    for (Ogre::Entity* sword : mSwords)
    {
        mSceneManager.destroyEntity(sword);
    }
    mSceneManager.destroyEntity(mBody);
    mSceneManager.destroySceneNode(mModelNode);
    mSceneManager.destroySceneNode(mNode);
}
//------------------------------------------------------------------------------------------
void CPlayer::spawn(rtc::Vector3 const& position, float const heading)
{
    mHeading            = heading;
    mHorizontalVelocity = rtc::Vector3::ZERO;
    mVerticalVelocity   = 0.0f;
    mGrounded           = true;
    mActor.setPosition(position);
    mActor.setVelocity(rtc::Vector3::ZERO);
    mActor.setOrientation(rtc::Quaternion(rtc::Angle::radians(heading), rtc::Vector3::UNIT_Y));
    mNode->setPosition(rtc::toOgre(position));
    mNode->setOrientation(rtc::toOgre(mActor.getOrientation()));
}
//------------------------------------------------------------------------------------------
void CPlayer::update(SPlayerInput const& input, float const deltaTime)
{
    mStomped       = false;
    mLandingImpact = 0.0f;
    if (deltaTime <= 0.0f)
    {
        return;
    }
    updateMovement(input, deltaTime);
    updateAnimation(deltaTime);
}
//------------------------------------------------------------------------------------------
void CPlayer::updateMovement(SPlayerInput const& input, float const deltaTime)
{
    using rtc::math::damp;
    using rtc::math::dampAngle;

    rtc::Vector3 const startPosition = mActor.getPosition();
    rtc::Vector3       position      = startPosition;

    // Attacking roots the player in place.
    bool const   attacking = mSliceTimer >= 0.0f;
    rtc::Vector3 move      = attacking ? rtc::Vector3::ZERO : rtc::Vector3(input.move.x, 0.0f, input.move.z);
    if (move.squaredLength() > 1.0f)
    {
        move.normalise();
    }

    rtc::Vector3 const desiredVelocity = move * (input.run ? kRunSpeed : kWalkSpeed);
    mHorizontalVelocity = damp(mHorizontalVelocity, desiredVelocity, mGrounded ? 10.0f : 2.5f, deltaTime);
    if (move.squaredLength() > 0.01f)
    {
        mHeading = dampAngle(mHeading, std::atan2(move.x, move.z), kTurnRate, deltaTime);
    }

    if (mGrounded && input.jump && !attacking)
    {
        mVerticalVelocity = kJumpSpeed;
        mGrounded         = false;
        mDancing          = false;
        play(kAnim_JumpStart, true);
    }
    if (mGrounded && input.action && !attacking)
    {
        mSliceTimer   = 0.0f;
        mStompPending = true;
        mDancing      = false;
        play(kAnim_Slice, true);
    }

    mVerticalVelocity -= kGravity * deltaTime;
    position += mHorizontalVelocity * deltaTime;
    position.y += mVerticalVelocity * deltaTime;
    if (position.y <= 0.0f)
    {
        if (!mGrounded)
        {
            mLandingImpact = -mVerticalVelocity;
            mLandTimer     = 0.25f;
            play(kAnim_JumpEnd, true);
        }
        position.y        = 0.0f;
        mVerticalVelocity = 0.0f;
        mGrounded         = true;
    }

    position              = mWorld.resolveCylinder(position, kRadius, kHeight);
    float constexpr limit = layout::kWorldHalfSize - 1.0f;
    position.x            = std::clamp(position.x, -limit, limit);
    position.z            = std::clamp(position.z, -limit, limit);

    mActor.setPosition(position);
    mActor.setVelocity((position - startPosition) / deltaTime);
    mActor.setOrientation(rtc::Quaternion(rtc::Angle::radians(mHeading), rtc::Vector3::UNIT_Y));
    mActor.setGrounded(mGrounded);
    mNode->setPosition(rtc::toOgre(position));
    mNode->setOrientation(rtc::toOgre(mActor.getOrientation()));
}
//------------------------------------------------------------------------------------------
void CPlayer::play(EAnim const anim, bool const restart)
{
    if (restart)
    {
        mAnims[anim]->setTimePosition(0.0f);
    }
    mAnims[anim]->setEnabled(true);
}
//------------------------------------------------------------------------------------------
void CPlayer::updateAnimation(float const deltaTime)
{
    rtc::Vector3 horizontal = mActor.getVelocity();
    horizontal.y            = 0.0f;
    float const speed       = horizontal.length();
    bool const  moving      = speed > 0.4f;

    mIdleTime  = moving || !mGrounded ? 0.0f : mIdleTime + deltaTime;
    mDancing   = mOnDanceFloor && mGrounded && mIdleTime > 0.4f && mSliceTimer < 0.0f;
    mLandTimer = std::max(0.0f, mLandTimer - deltaTime);

    // Choose what should be playing on the lower and upper body.
    mTargetWeights.fill(0.0f);
    if (!mGrounded)
    {
        mTargetWeights[mAnims[kAnim_JumpStart]->hasEnded() ? kAnim_JumpLoop : kAnim_JumpStart] = 1.0f;
        mTargetWeights[kAnim_IdleTop]                                                          = 1.0f;
    }
    else if (mDancing)
    {
        mTargetWeights[kAnim_Dance] = 1.0f;
    }
    else
    {
        if (mLandTimer > 0.0f)
        {
            mTargetWeights[kAnim_JumpEnd] = 1.0f;
        }
        else
        {
            mTargetWeights[moving ? kAnim_RunBase : kAnim_IdleBase] = 1.0f;
        }
        mTargetWeights[moving ? kAnim_RunTop : kAnim_IdleTop] = 1.0f;
    }

    if (mSliceTimer >= 0.0f)
    {
        mTargetWeights[kAnim_IdleTop] = 0.0f;
        mTargetWeights[kAnim_RunTop]  = 0.0f;
        mTargetWeights[kAnim_Slice]   = 1.0f;
        mSliceTimer += deltaTime;
        float const length = mAnims[kAnim_Slice]->getLength();
        if (mStompPending && mSliceTimer >= length * kStompPoint)
        {
            mStomped      = true;
            mStompPending = false;
        }
        if (mSliceTimer >= length)
        {
            mSliceTimer = -1.0f;
        }
    }

    // Run cycles play faster the faster the player moves.
    float const runRate = std::clamp(speed / kWalkSpeed, 0.6f, 1.8f);
    for (int i = 0; i < kAnimCount; ++i)
    {
        Ogre::AnimationState* state  = mAnims[i];
        float const           target = mTargetWeights[i];
        float                 weight = state->getWeight();
        weight                       = target > weight ? std::min(target, weight + kFadeSpeed * deltaTime)
                                                       : std::max(target, weight - kFadeSpeed * deltaTime);
        state->setWeight(weight);
        state->setEnabled(weight > 0.0f);
        if (weight > 0.0f)
        {
            bool const isRun = i == kAnim_RunBase || i == kAnim_RunTop;
            state->addTime(deltaTime * (isRun ? runRate : 1.0f));
        }
    }
}

} // namespace showcase
