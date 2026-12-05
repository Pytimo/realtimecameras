#pragma once

#include "math/angle.h"
#include "math/vector3.h"

#include <cmath>

namespace rtc {

/// A rotation (unit quaternion). See math/vector3.h for the coordinate conventions.
struct Quaternion
{
    float w = 1.0f;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Quaternion() = default;
    constexpr Quaternion(float const w_, float const x_, float const y_, float const z_)
        : w(w_)
        , x(x_)
        , y(y_)
        , z(z_)
    {
    }

    /// Rotation of @p angle about the unit vector @p axis (right-handed).
    Quaternion(Angle const angle, Vector3 const& axis)
    {
        float const half = angle.valueRadians() * 0.5f;
        float const s    = std::sin(half);
        w                = std::cos(half);
        x                = axis.x * s;
        y                = axis.y * s;
        z                = axis.z * s;
    }

    /// The rotation that takes the world axes to @p xAxis, @p yAxis and @p zAxis (an
    /// orthonormal, right-handed basis).
    Quaternion(Vector3 const& xAxis, Vector3 const& yAxis, Vector3 const& zAxis)
    {
        // Rotation matrix columns are the axes (Shoemake's method).
        float const m00 = xAxis.x, m01 = yAxis.x, m02 = zAxis.x;
        float const m10 = xAxis.y, m11 = yAxis.y, m12 = zAxis.y;
        float const m20 = xAxis.z, m21 = yAxis.z, m22 = zAxis.z;
        float const trace = m00 + m11 + m22;
        if (trace > 0.0f)
        {
            float const s = std::sqrt(trace + 1.0f) * 2.0f;
            w             = 0.25f * s;
            x             = (m21 - m12) / s;
            y             = (m02 - m20) / s;
            z             = (m10 - m01) / s;
        }
        else if (m00 > m11 && m00 > m22)
        {
            float const s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
            w             = (m21 - m12) / s;
            x             = 0.25f * s;
            y             = (m01 + m10) / s;
            z             = (m02 + m20) / s;
        }
        else if (m11 > m22)
        {
            float const s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
            w             = (m02 - m20) / s;
            x             = (m01 + m10) / s;
            y             = 0.25f * s;
            z             = (m12 + m21) / s;
        }
        else
        {
            float const s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
            w             = (m10 - m01) / s;
            x             = (m02 + m20) / s;
            y             = (m12 + m21) / s;
            z             = 0.25f * s;
        }
    }

    [[nodiscard]] constexpr Quaternion operator*(Quaternion const& q) const
    {
        return {w * q.w - x * q.x - y * q.y - z * q.z, w * q.x + x * q.w + y * q.z - z * q.y,
                w * q.y + y * q.w + z * q.x - x * q.z, w * q.z + z * q.w + x * q.y - y * q.x};
    }

    /// Rotates a vector.
    [[nodiscard]] constexpr Vector3 operator*(Vector3 const& v) const
    {
        Vector3 const axis(x, y, z);
        Vector3 const uv  = axis.crossProduct(v) * (2.0f * w);
        Vector3 const uuv = axis.crossProduct(axis.crossProduct(v)) * 2.0f;
        return v + uv + uuv;
    }

    [[nodiscard]] constexpr Quaternion operator+(Quaternion const& q) const
    {
        return {w + q.w, x + q.x, y + q.y, z + q.z};
    }
    [[nodiscard]] constexpr Quaternion operator*(float const s) const { return {w * s, x * s, y * s, z * s}; }
    [[nodiscard]] constexpr Quaternion operator-() const { return {-w, -x, -y, -z}; }
    [[nodiscard]] constexpr bool       operator==(Quaternion const&) const = default;

    [[nodiscard]] constexpr float Dot(Quaternion const& q) const { return w * q.w + x * q.x + y * q.y + z * q.z; }
    /// Squared length (OGRE's naming).
    [[nodiscard]] constexpr float Norm() const { return Dot(*this); }

    float normalise()
    {
        float const len = std::sqrt(Norm());
        if (len > 1e-8f)
        {
            float const inverse = 1.0f / len;
            w *= inverse;
            x *= inverse;
            y *= inverse;
            z *= inverse;
        }
        return len;
    }

    [[nodiscard]] Quaternion Inverse() const
    {
        float const norm = Norm();
        if (norm <= 0.0f)
        {
            return {0.0f, 0.0f, 0.0f, 0.0f};
        }
        float const inverse = 1.0f / norm;
        return {w * inverse, -x * inverse, -y * inverse, -z * inverse};
    }

    /// Spherical interpolation. @p t outside [0, 1] extrapolates along the same arc.
    [[nodiscard]] static Quaternion Slerp(float const t, Quaternion const& from, Quaternion const& to,
                                          bool const shortestPath = false)
    {
        float      cosine = from.Dot(to);
        Quaternion target = to;
        if (cosine < 0.0f && shortestPath)
        {
            cosine = -cosine;
            target = -to;
        }
        if (std::abs(cosine) < 1.0f - 1e-3f)
        {
            float const sine    = std::sqrt(1.0f - cosine * cosine);
            float const angle   = std::atan2(sine, cosine);
            float const inverse = 1.0f / sine;
            return from * (std::sin((1.0f - t) * angle) * inverse) + target * (std::sin(t * angle) * inverse);
        }
        // Nearly parallel: linear interpolation is accurate and avoids dividing by ~0.
        Quaternion result = from * (1.0f - t) + target * t;
        result.normalise();
        return result;
    }

    static Quaternion const IDENTITY;
};

inline Quaternion const Quaternion::IDENTITY{1.0f, 0.0f, 0.0f, 0.0f};

} // namespace rtc
