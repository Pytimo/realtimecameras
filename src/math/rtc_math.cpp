#include "math/rtc_math.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace rtc::math {

//------------------------------------------------------------------------------------------
float wrapAngle(float const radians)
{
    float wrapped = std::fmod(radians + kPi, kTwoPi);
    if (wrapped < 0.0f)
    {
        wrapped += kTwoPi;
    }
    return wrapped - kPi;
}
//------------------------------------------------------------------------------------------
float angleDelta(float const fromRadians, float const toRadians)
{
    return wrapAngle(toRadians - fromRadians);
}
//------------------------------------------------------------------------------------------
float damp(float const current, float const target, float const lambda, float const deltaTime)
{
    return lerp(current, target, 1.0f - std::exp(-lambda * deltaTime));
}
//------------------------------------------------------------------------------------------
Vector3 damp(Vector3 const& current, Vector3 const& target, float const lambda, float const deltaTime)
{
    return lerp(current, target, 1.0f - std::exp(-lambda * deltaTime));
}
//------------------------------------------------------------------------------------------
float dampAngle(float const current, float const target, float const lambda, float const deltaTime)
{
    float const delta = angleDelta(current, target);
    return wrapAngle(current + delta * (1.0f - std::exp(-lambda * deltaTime)));
}
//------------------------------------------------------------------------------------------
Quaternion damp(Quaternion const& current, Quaternion const& target, float const lambda, float const deltaTime)
{
    float const t      = 1.0f - std::exp(-lambda * deltaTime);
    Quaternion  result = Quaternion::Slerp(t, current, target, true);
    result.normalise();
    return result;
}
//------------------------------------------------------------------------------------------
float smoothDamp(float const current, float target, float& velocity, float smoothTime, float const deltaTime,
                 float const maxSpeed)
{
    if (deltaTime <= 0.0f)
    {
        return current;
    }

    smoothTime        = std::max(0.0001f, smoothTime);
    float const omega = 2.0f / smoothTime;
    float const x     = omega * deltaTime;
    float const decay = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);

    float const originalTarget = target;
    float const maxChange      = maxSpeed * smoothTime;
    float const change         = std::clamp(current - target, -maxChange, maxChange);
    target                     = current - change;

    float const temp = (velocity + omega * change) * deltaTime;
    velocity         = (velocity - omega * temp) * decay;
    float output     = target + (change + temp) * decay;

    // Never overshoot the original target.
    if ((originalTarget - current > 0.0f) == (output > originalTarget))
    {
        output   = originalTarget;
        velocity = 0.0f;
    }
    return output;
}
//------------------------------------------------------------------------------------------
Vector3 smoothDamp(Vector3 const& current, Vector3 const& originalTarget, Vector3& velocity, float smoothTime,
                   float const deltaTime, float const maxSpeed)
{
    if (deltaTime <= 0.0f)
    {
        return current;
    }

    smoothTime        = std::max(0.0001f, smoothTime);
    float const omega = 2.0f / smoothTime;
    float const x     = omega * deltaTime;
    float const decay = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);

    Vector3     change    = current - originalTarget;
    float const maxChange = maxSpeed * smoothTime;
    if (change.squaredLength() > maxChange * maxChange)
    {
        change = change.normalisedCopy() * maxChange;
    }
    Vector3 const target = current - change;

    Vector3 const temp = (velocity + omega * change) * deltaTime;
    velocity           = (velocity - omega * temp) * decay;
    Vector3 output     = target + (change + temp) * decay;

    // Never overshoot the original target.
    if ((originalTarget - current).dotProduct(output - originalTarget) > 0.0f)
    {
        output   = originalTarget;
        velocity = Vector3::ZERO;
    }
    return output;
}
//------------------------------------------------------------------------------------------
float ease(EEasing const easing, float t)
{
    t = clamp01(t);
    switch (easing)
    {
        case EEasing::Linear:       return t;
        case EEasing::SmoothStep:   return t * t * (3.0f - 2.0f * t);
        case EEasing::SmootherStep: return t * t * t * (t * (6.0f * t - 15.0f) + 10.0f);
        case EEasing::EaseInQuad:   return t * t;
        case EEasing::EaseOutQuad:  return 1.0f - (1.0f - t) * (1.0f - t);
        case EEasing::EaseInOutCubic:
        {
            if (t < 0.5f)
            {
                return 4.0f * t * t * t;
            }
            float const u = -2.0f * t + 2.0f;
            return 1.0f - u * u * u * 0.5f;
        }
        case EEasing::EaseOutBack:
        {
            float constexpr c1 = 1.70158f;
            float constexpr c3 = c1 + 1.0f;
            float const u      = t - 1.0f;
            return 1.0f + c3 * u * u * u + c1 * u * u;
        }
    }
    return t;
}
//------------------------------------------------------------------------------------------
char const* toString(EEasing const easing)
{
    switch (easing)
    {
        case EEasing::Linear:         return "Linear";
        case EEasing::SmoothStep:     return "Smooth step";
        case EEasing::SmootherStep:   return "Smoother step";
        case EEasing::EaseInQuad:     return "Ease in (quad)";
        case EEasing::EaseOutQuad:    return "Ease out (quad)";
        case EEasing::EaseInOutCubic: return "Ease in-out (cubic)";
        case EEasing::EaseOutBack:    return "Ease out (back)";
    }
    return "Unknown";
}
//------------------------------------------------------------------------------------------
std::span<EEasing const> allEasings()
{
    static constexpr std::array kEasings{
        EEasing::Linear,      EEasing::SmoothStep,     EEasing::SmootherStep, EEasing::EaseInQuad,
        EEasing::EaseOutQuad, EEasing::EaseInOutCubic, EEasing::EaseOutBack,
    };
    return kEasings;
}
//------------------------------------------------------------------------------------------
namespace {

float latticeGradient(std::int32_t const cell, std::uint32_t const seed)
{
    std::uint32_t h = static_cast<std::uint32_t>(cell) * 0x9E3779B1u ^ (seed * 0x85EBCA77u + 0x27D4EB2Fu);
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    h ^= h >> 15;
    return static_cast<float>(h & 0xFFFFu) / 32767.5f - 1.0f;
}

} // namespace
//------------------------------------------------------------------------------------------
float gradientNoise(float const x, std::uint32_t const seed)
{
    float const cellFloor = std::floor(x);
    auto const  cell      = static_cast<std::int32_t>(cellFloor);
    float const t         = x - cellFloor;

    float const v0   = latticeGradient(cell, seed) * t;
    float const v1   = latticeGradient(cell + 1, seed) * (t - 1.0f);
    float const fade = t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);

    // 1D gradient noise lies in [-0.5, 0.5]; scale to roughly [-1, 1].
    return 2.0f * lerp(v0, v1, fade);
}
//------------------------------------------------------------------------------------------
Quaternion lookRotation(Vector3 const& forward, Vector3 const& worldUp)
{
    if (forward.squaredLength() < 1e-12f)
    {
        return Quaternion::IDENTITY;
    }

    Vector3 const zAxis = -forward.normalisedCopy();
    Vector3       xAxis = worldUp.crossProduct(zAxis);
    if (xAxis.squaredLength() < 1e-8f)
    {
        // Looking straight along worldUp: any perpendicular axis will do.
        Vector3 const alternateUp = std::abs(zAxis.z) < 0.9f ? Vector3::UNIT_Z : Vector3::UNIT_X;
        xAxis                     = alternateUp.crossProduct(zAxis);
    }
    xAxis.normalise();
    Vector3 const yAxis = zAxis.crossProduct(xAxis);

    Quaternion result(xAxis, yAxis, zAxis);
    result.normalise();
    return result;
}
//------------------------------------------------------------------------------------------
Vector3 slerpDirection(Vector3 const& from, Vector3 const& to, float const t, Vector3 const& fallbackAxis)
{
    if (from.squaredLength() < 1e-12f || to.squaredLength() < 1e-12f)
    {
        Vector3 const blended = lerp(from, to, t);
        return blended.squaredLength() > 1e-12f ? blended.normalisedCopy() : fallbackAxis;
    }

    Vector3 const a        = from.normalisedCopy();
    Vector3 const b        = to.normalisedCopy();
    float const   cosAngle = std::clamp(a.dotProduct(b), -1.0f, 1.0f);

    if (cosAngle > 0.9995f)
    {
        return lerp(a, b, t).normalisedCopy();
    }

    if (cosAngle < -0.9995f)
    {
        // Opposite directions: rotate about an axis perpendicular to a, preferring fallbackAxis.
        Vector3 axis = fallbackAxis - a * a.dotProduct(fallbackAxis);
        if (axis.squaredLength() < 1e-6f)
        {
            axis = a.perpendicular();
        }
        axis.normalise();
        return Quaternion(Angle::radians(kPi * t), axis) * a;
    }

    float const   angle = std::acos(cosAngle) * t;
    Vector3 const ortho = (b - a * cosAngle).normalisedCopy();
    return a * std::cos(angle) + ortho * std::sin(angle);
}
//------------------------------------------------------------------------------------------
void forwardToYawPitch(Vector3 const& forward, float& yawRadians, float& pitchRadians)
{
    Vector3 const f = forward.normalisedCopy();
    yawRadians      = std::atan2(-f.x, -f.z);
    pitchRadians    = std::asin(std::clamp(f.y, -1.0f, 1.0f));
}
//------------------------------------------------------------------------------------------
Quaternion yawPitchToOrientation(float const yawRadians, float const pitchRadians)
{
    return Quaternion(Angle::radians(yawRadians), Vector3::UNIT_Y) *
           Quaternion(Angle::radians(pitchRadians), Vector3::UNIT_X);
}
//------------------------------------------------------------------------------------------
Vector3 sphericalOffset(float const azimuthRadians, float const elevationRadians, float const distance)
{
    float const horizontal = std::cos(elevationRadians);
    return Vector3(std::sin(azimuthRadians) * horizontal, std::sin(elevationRadians),
                   std::cos(azimuthRadians) * horizontal) *
           distance;
}

} // namespace rtc::math
