#pragma once

// Small, engine-agnostic helpers used throughout the camera system: frame-rate independent
// damping, easing curves for transitions, smooth noise for camera shake and orientation
// construction. Built only on the library's own math types.

#include "math/angle.h"
#include "math/quaternion.h"
#include "math/vector3.h"

#include <cstdint>
#include <limits>
#include <span>

namespace rtc::math {

inline constexpr float kPi    = 3.14159265358979323846f;
inline constexpr float kTwoPi = 2.0f * kPi;

constexpr float clamp01(float const value)
{
    return value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

constexpr float lerp(float const a, float const b, float const t)
{
    return a + (b - a) * t;
}

inline Vector3 lerp(Vector3 const& a, Vector3 const& b, float const t)
{
    return a + (b - a) * t;
}

/// Wraps an angle in radians to the range [-pi, pi].
float wrapAngle(float radians);

/// Shortest signed angular difference (to - from), in radians.
float angleDelta(float fromRadians, float toRadians);

// -----------------------------------------------------------------------------------------
// Damping
// -----------------------------------------------------------------------------------------

/// Exponential decay towards a target. @p lambda is the convergence rate (1/s); the result is
/// independent of how @p deltaTime is subdivided.
float   damp(float current, float target, float lambda, float deltaTime);
Vector3 damp(Vector3 const& current, Vector3 const& target, float lambda, float deltaTime);

/// Exponential decay between angles (radians) along the shortest arc.
float dampAngle(float current, float target, float lambda, float deltaTime);

/// Exponential decay between orientations along the shortest arc.
Quaternion damp(Quaternion const& current, Quaternion const& target, float lambda, float deltaTime);

/// Critically damped spring (Game Programming Gems 4, "Critically Damped Ease-In/Ease-Out
/// Smoothing"). Reaches the target in roughly @p smoothTime seconds without overshooting.
/// @p velocity carries state between calls.
float smoothDamp(float current, float target, float& velocity, float smoothTime, float deltaTime,
                 float maxSpeed = std::numeric_limits<float>::infinity());

Vector3 smoothDamp(Vector3 const& current, Vector3 const& target, Vector3& velocity, float smoothTime, float deltaTime,
                   float maxSpeed = std::numeric_limits<float>::infinity());

// -----------------------------------------------------------------------------------------
// Easing
// -----------------------------------------------------------------------------------------

enum class EEasing
{
    Linear,
    SmoothStep,
    SmootherStep,
    EaseInQuad,
    EaseOutQuad,
    EaseInOutCubic,
    EaseOutBack,
};

/// Maps @p t in [0,1] through the easing curve; ease(e, 0) == 0 and ease(e, 1) == 1.
float                    ease(EEasing easing, float t);
char const*              toString(EEasing easing);
std::span<EEasing const> allEasings();

// -----------------------------------------------------------------------------------------
// Noise
// -----------------------------------------------------------------------------------------

/// Smooth 1D gradient noise in roughly [-1, 1]. Continuous in @p x; different seeds give
/// uncorrelated signals.
float gradientNoise(float x, std::uint32_t seed);

// -----------------------------------------------------------------------------------------
// Orientation
// -----------------------------------------------------------------------------------------

/// Orientation whose -Z axis (the camera forward axis) points along @p forward, keeping the
/// camera's up close to @p worldUp. Handles forward parallel to worldUp.
Quaternion lookRotation(Vector3 const& forward, Vector3 const& worldUp = Vector3::UNIT_Y);

/// Spherical interpolation between two (not necessarily unit) directions. Returns a unit vector.
Vector3 slerpDirection(Vector3 const& from, Vector3 const& to, float t, Vector3 const& fallbackAxis = Vector3::UNIT_Y);

/// Yaw (about +Y) and pitch (about the local X axis) for a camera looking along @p forward.
/// yaw == 0 looks down -Z.
void forwardToYawPitch(Vector3 const& forward, float& yawRadians, float& pitchRadians);

/// Orientation for a camera with the given yaw and pitch (no roll).
Quaternion yawPitchToOrientation(float yawRadians, float pitchRadians);

/// Offset from a focus point to a camera at the given azimuth/elevation/distance.
/// azimuth == 0 places the camera on the +Z side of the focus, looking towards -Z.
Vector3 sphericalOffset(float azimuthRadians, float elevationRadians, float distance);

} // namespace rtc::math
