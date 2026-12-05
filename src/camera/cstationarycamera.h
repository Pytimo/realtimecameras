#pragma once

#include "camera/cgamecamera.h"

namespace rtc {

class CActor;

/// A camera fixed in place that turns to track a target, like a security camera or the
/// fixed angles of classic survival-horror games.
///
/// With auto-zoom enabled it narrows its field of view as the target moves away, keeping a
/// constant amount of the scene (framingHeight metres) visible around the subject.
class CStationaryCamera : public CGameCamera
{
public:
    static constexpr ECameraType kType = ECameraType::Stationary;

    CStationaryCamera(TCameraId cameraId, std::string name);

    void update(SControllerData const& input, float deltaTime) override;
    void onActivate(SCameraState const& previous) override;
    void drawDebug(IDebugDraw& draw) const override;

    void setPosition(Vector3 const& position) { mState.position = position; }
    void setTarget(CActor const* target) { mTarget = target; }
    void setTargetHeight(float const height) { mTargetHeight = height; }
    void setLookAtPoint(Vector3 const& point) { mLookAtPoint = point; }
    void setOrientationDamping(float const rate) { mOrientationDamping = rate; }

    void               setAutoZoom(bool const enabled) { mAutoZoom = enabled; }
    [[nodiscard]] bool isAutoZoom() const { return mAutoZoom; }
    void               setFramingHeight(float const metres) { mFramingHeight = metres; }
    void               setFovLimits(Angle const minFov, Angle const maxFov)
    {
        mMinFov = minFov;
        mMaxFov = maxFov;
    }
    void setZoomDamping(float const rate) { mZoomDamping = rate; }

private:
    [[nodiscard]] Vector3 lookTarget() const;
    void                  aim(float deltaTime, bool snap);

    CActor const* mTarget             = nullptr;
    float         mTargetHeight       = 1.2f;
    Vector3       mLookAtPoint        = Vector3::ZERO;
    float         mOrientationDamping = 5.0f;

    bool  mAutoZoom      = false;
    float mFramingHeight = 5.0f;
    Angle mMinFov        = Angle::degrees(12.0f);
    Angle mMaxFov        = Angle::degrees(70.0f);
    float mZoomDamping   = 3.0f;
};

} // namespace rtc
