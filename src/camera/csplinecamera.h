#pragma once

#include "camera/cgamecamera.h"
#include "math/ccatmullromspline.h"

namespace rtc {

class CActor;

/// A camera constrained to a path.
///
/// * Track mode: a "rail" or dolly camera. It slides along the path to stay level with its
///   target (the closest point on the path) and keeps the target framed.
/// * Timed mode: moves along the path over a fixed duration. Used for fly-throughs and
///   cinematics, often with a second "look-at" path that the camera aims along.
class CSplineCamera : public CGameCamera
{
public:
    static constexpr ECameraType kType = ECameraType::Spline;

    enum class EMode
    {
        Track,
        Timed,
    };

    enum class ELookMode
    {
        Target,     ///< Aim at the target actor (plus target height).
        Tangent,    ///< Aim along the direction of travel.
        LookPath,   ///< Aim at the matching point on a second spline.
        FixedPoint, ///< Aim at a fixed world position.
    };

    CSplineCamera(TCameraId cameraId, std::string name);

    void update(SControllerData const& input, float deltaTime) override;
    void onActivate(SCameraState const& previous) override;
    void drawDebug(IDebugDraw& draw) const override;

    void                                   setPath(CCatmullRomSpline path);
    [[nodiscard]] CCatmullRomSpline const& getPath() const { return mPath; }
    void                                   setLookPath(CCatmullRomSpline path) { mLookPath = std::move(path); }
    [[nodiscard]] CCatmullRomSpline const& getLookPath() const { return mLookPath; }

    void                    setMode(EMode const mode) { mMode = mode; }
    [[nodiscard]] EMode     getMode() const { return mMode; }
    void                    setLookMode(ELookMode const lookMode) { mLookMode = lookMode; }
    [[nodiscard]] ELookMode getLookMode() const { return mLookMode; }

    void setTarget(CActor const* target) { mTarget = target; }
    void setTargetHeight(float const height) { mTargetHeight = height; }
    void setLookAtPoint(Vector3 const& point) { mLookAtPoint = point; }
    /// Orientation smoothing rate (1/s); 0 aims instantly.
    void setOrientationDamping(float const rate) { mOrientationDamping = rate; }

    // Track mode
    void setTrackSmoothTime(float const seconds) { mTrackSmoothTime = seconds; }
    /// Stay this far ahead (positive) or behind along the path from the target's closest point.
    void setTrackLead(float const distance) { mTrackLead = distance; }

    // Timed mode
    void                setDuration(float const seconds) { mDuration = seconds; }
    void                setEasing(math::EEasing const easing) { mEasing = easing; }
    void                setLooping(bool const looping) { mLooping = looping; }
    void                restart();
    [[nodiscard]] bool  isFinished() const { return mFinished; }
    [[nodiscard]] float getProgress() const;

    [[nodiscard]] float getDistanceAlongPath() const { return mDistanceAlongPath; }

private:
    [[nodiscard]] float trackedDistance() const;
    void                place(float deltaTime, bool snap);

    CCatmullRomSpline mPath;
    CCatmullRomSpline mLookPath;
    EMode             mMode     = EMode::Track;
    ELookMode         mLookMode = ELookMode::Target;

    CActor const* mTarget             = nullptr;
    float         mTargetHeight       = 1.5f;
    Vector3       mLookAtPoint        = Vector3::ZERO;
    float         mOrientationDamping = 8.0f;

    float mTrackSmoothTime = 0.35f;
    float mTrackLead       = 0.0f;

    float         mDuration = 10.0f;
    math::EEasing mEasing   = math::EEasing::SmoothStep;
    bool          mLooping  = false;
    float         mTime     = 0.0f;
    bool          mFinished = false;

    float   mDistanceAlongPath         = 0.0f;
    float   mDistanceAlongPathVelocity = 0.0f;
    Vector3 mLookTarget                = Vector3::ZERO;
    bool    mInitialised               = false;
};

} // namespace rtc
