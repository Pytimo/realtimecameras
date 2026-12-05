#pragma once

#include "camera/cgamecamera.h"

namespace rtc {

/// Free-flying first person camera: the move stick moves along the view direction, the mouse
/// or look stick turns. Also the classic "debug camera".
class CFirstPersonCamera : public CGameCamera
{
public:
    static constexpr ECameraType kType = ECameraType::FirstPerson;

    CFirstPersonCamera(TCameraId cameraId, std::string name);

    void update(SControllerData const& input, float deltaTime) override;
    void onActivate(SCameraState const& previous) override;

    void setPosition(Vector3 const& position);
    void lookAt(Vector3 const& target);
    void setYawPitch(Angle yaw, Angle pitch);

    [[nodiscard]] Vector3 const& getPosition() const { return mState.position; }
    [[nodiscard]] Angle          getYaw() const { return Angle::radians(mYaw); }
    [[nodiscard]] Angle          getPitch() const { return Angle::radians(mPitch); }

    /// Units per second.
    void                setMoveSpeed(float const speed) { mMoveSpeed = speed; }
    [[nodiscard]] float getMoveSpeed() const { return mMoveSpeed; }
    void                setBoostMultiplier(float const multiplier) { mBoostMultiplier = multiplier; }

    /// Degrees of rotation per pixel of mouse movement.
    void setMouseSensitivity(Angle const perPixel) { mMouseSensitivity = perPixel; }
    /// Degrees per second at full look-stick deflection.
    void setStickLookRate(Angle const perSecond) { mStickLookRate = perSecond; }
    void setPitchLimit(Angle const limit) { mPitchLimit = limit; }

    /// When set, the camera takes over the pose a viewport was showing when it activates
    /// (detach a debug camera from wherever the game camera was).
    void setInheritOnActivate(bool const inherit) { mInheritOnActivate = inherit; }

private:
    void rebuildOrientation();

    float   mYaw      = 0.0f;
    float   mPitch    = 0.0f;
    Vector3 mVelocity = Vector3::ZERO;

    float mMoveSpeed         = 100.0f;
    float mBoostMultiplier   = 3.0f;
    Angle mMouseSensitivity  = Angle::degrees(0.15f);
    Angle mStickLookRate     = Angle::degrees(120.0f);
    Angle mPitchLimit        = Angle::degrees(89.0f);
    bool  mInheritOnActivate = false;
};

} // namespace rtc
