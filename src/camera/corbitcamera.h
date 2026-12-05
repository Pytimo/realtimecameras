#pragma once

#include "camera/cgamecamera.h"

namespace rtc {

class CActor;

struct SOrbitSettings
{
    float distance        = 10.0f;
    float minDistance     = 1.0f;
    float maxDistance     = 500.0f;
    float zoomStep        = 1.0f;
    Angle elevation       = Angle::degrees(30.0f);
    Angle minElevation    = Angle::degrees(-10.0f);
    Angle maxElevation    = Angle::degrees(89.0f);
    Angle autoRotateSpeed = Angle::degrees(0.0f); ///< Degrees per second; turntable spin.

    bool  userControl      = true;
    Angle mouseSensitivity = Angle::degrees(0.25f);
    Angle stickLookRate    = Angle::degrees(120.0f);

    float   angleDampRate   = 10.0f; ///< How quickly the orbit follows input (1/s).
    float   focusSmoothTime = 0.3f;
    Vector3 focusOffset     = Vector3::ZERO; ///< Added to the target's position.
};

/// Orbits a point or an actor at a given azimuth, elevation and distance. Useful for
/// inspection cameras, turntables and overview ("director") views.
class COrbitCamera : public CGameCamera
{
public:
    static constexpr ECameraType kType = ECameraType::Orbit;

    COrbitCamera(TCameraId cameraId, std::string name);

    void update(SControllerData const& input, float deltaTime) override;
    void drawDebug(IDebugDraw& draw) const override;

    void                        setFocusPoint(Vector3 const& focus);
    void                        setTarget(CActor const* target) { mTarget = target; }
    [[nodiscard]] CActor const* getTarget() const { return mTarget; }

    /// Jumps the orbit to a pose without smoothing.
    void setOrbit(Angle azimuth, Angle elevation, float distance);

    [[nodiscard]] SOrbitSettings&       settings() { return mSettings; }
    [[nodiscard]] SOrbitSettings const& settings() const { return mSettings; }

    [[nodiscard]] Angle getAzimuth() const { return Angle::radians(mAzimuth); }
    [[nodiscard]] Angle getElevation() const { return Angle::radians(mElevation); }
    [[nodiscard]] float getDistance() const { return mDistance; }

private:
    [[nodiscard]] Vector3 desiredFocus() const;
    void                  rebuildState();

    SOrbitSettings mSettings;
    CActor const*  mTarget     = nullptr;
    Vector3        mFixedFocus = Vector3::ZERO;

    float   mAzimuth         = 0.0f;
    float   mElevation       = 0.0f;
    float   mDistance        = 10.0f;
    float   mAzimuthTarget   = 0.0f;
    float   mElevationTarget = 0.0f;
    float   mDistanceTarget  = 10.0f;
    Vector3 mFocus           = Vector3::ZERO;
    Vector3 mFocusVelocity   = Vector3::ZERO;
    bool    mInitialised     = false;
};

} // namespace rtc
