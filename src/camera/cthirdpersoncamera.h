#pragma once

#include "camera/cgamecamera.h"

#include <optional>

namespace rtc {

class CActor;
class ICollisionWorld;
struct SRayHit;

/// Tuning for CThirdPersonCamera. The defaults suit a human-sized subject in metres.
struct SThirdPersonSettings
{
    // Framing
    float distance         = 6.0f; ///< Preferred distance from the pivot.
    float minDistance      = 2.0f;
    float maxDistance      = 14.0f;
    float zoomStep         = 0.75f; ///< Distance change per zoom step (mouse wheel notch).
    float pivotHeight      = 1.6f;  ///< Pivot height above the subject's feet.
    float shoulderOffset   = 0.0f;  ///< Sideways offset; positive is over the right shoulder.
    Angle defaultElevation = Angle::degrees(18.0f);
    Angle minElevation     = Angle::degrees(-25.0f);
    Angle maxElevation     = Angle::degrees(70.0f);

    // Control
    bool  userControl      = true;
    Angle mouseSensitivity = Angle::degrees(0.2f);   ///< Per pixel.
    Angle stickLookRate    = Angle::degrees(150.0f); ///< Per second at full deflection.

    /// Swing back behind the subject's direction of travel after this long without look input.
    bool  autoFollow         = true;
    float autoFollowDelay    = 1.25f;
    float autoFollowRate     = 1.6f; ///< Exponential rate, 1/s.
    float autoFollowMinSpeed = 0.5f;

    /// Lock the camera to a world azimuth (overhead / side-on presets). Disables auto-follow
    /// and horizontal look input.
    std::optional<Angle> fixedAzimuth;

    // Motion
    float focusSmoothTime         = 0.12f; ///< Lag of the framed point behind the subject.
    float pivotVerticalSmoothTime = 0.25f; ///< Extra vertical lag so jumps don't jerk the view.
    float lookAheadTime           = 0.35f; ///< Lead the subject by this many seconds of velocity.
    float lookAheadSmoothTime     = 0.5f;
    float maxLookAhead            = 2.5f;

    // Collision
    bool  collision            = true;
    float collisionRadius      = 0.3f;
    float minCollisionDistance = 0.6f;
    float collisionReturnTime  = 0.35f; ///< Easing time when moving back out after an occlusion.
};

/// Chase camera that follows an actor: user-controllable orbit, automatic re-centring behind
/// the direction of travel, velocity look-ahead, vertical damping and occlusion avoidance.
///
/// Collision handling is asymmetric: the camera snaps in front of an obstruction immediately
/// (never show the inside of a wall) and eases back out once it clears (avoid "breathing").
class CThirdPersonCamera : public CGameCamera
{
public:
    static constexpr ECameraType kType = ECameraType::ThirdPerson;

    CThirdPersonCamera(TCameraId cameraId, std::string name);
    ~CThirdPersonCamera() override;

    void update(SControllerData const& input, float deltaTime) override;
    void onActivate(SCameraState const& previous) override;
    void drawDebug(IDebugDraw& draw) const override;

    void setTarget(CActor const* target)
    {
        mTarget      = target;
        mInitialised = false;
    }
    [[nodiscard]] CActor const* getTarget() const { return mTarget; }

    void setCollisionWorld(ICollisionWorld const* world) { mCollisionWorld = world; }

    [[nodiscard]] SThirdPersonSettings&       settings() { return mSettings; }
    [[nodiscard]] SThirdPersonSettings const& settings() const { return mSettings; }

    /// Places the camera directly behind the subject with all smoothing reset.
    void snapBehindTarget();

    [[nodiscard]] Angle getAzimuth() const { return Angle::radians(mAzimuth); }
    [[nodiscard]] Angle getElevation() const { return Angle::radians(mElevation); }
    /// True while an obstruction is pulling the camera closer than it wants to be.
    [[nodiscard]] bool isObstructed() const { return mObstructed; }

private:
    void                  resetSmoothing();
    void                  step(SControllerData const& input, float deltaTime);
    [[nodiscard]] Vector3 pivotFor(Vector3 const& subjectPosition) const;

    SThirdPersonSettings   mSettings;
    CActor const*          mTarget         = nullptr;
    ICollisionWorld const* mCollisionWorld = nullptr;
    bool                   mInitialised    = false;

    float mAzimuth        = 0.0f;
    float mElevation      = 0.0f;
    float mDistance       = 6.0f;
    float mDistanceTarget = 6.0f;
    float mTimeSinceLook  = 0.0f;

    float   mPivotY            = 0.0f;
    float   mPivotYVelocity    = 0.0f;
    Vector3 mFocus             = Vector3::ZERO;
    Vector3 mFocusVelocity     = Vector3::ZERO;
    Vector3 mLookAhead         = Vector3::ZERO;
    Vector3 mLookAheadVelocity = Vector3::ZERO;

    float mCollisionDistance         = 0.0f;
    float mCollisionDistanceVelocity = 0.0f;
    bool  mObstructed                = false;

    // Kept for debug drawing.
    Vector3                mDebugPivot = Vector3::ZERO;
    Vector3                mDebugIdeal = Vector3::ZERO;
    std::optional<Vector3> mDebugHitPoint;
};

} // namespace rtc
