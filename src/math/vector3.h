#pragma once

// The camera system's own math types have no dependencies, so the library can move between
// engines. Method names deliberately mirror OGRE's (dotProduct, normalisedCopy, ...), which
// the code was originally written against.
//
// Conventions used throughout the camera system: right-handed coordinates, +Y up, and
// cameras look down their local -Z axis. Engines with other conventions convert in their
// adapter layer (see ogre/ogreconversions.h for the OGRE one).

#include <cmath>
#include <cstddef>

namespace rtc {

struct Vector3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    constexpr Vector3() = default;
    constexpr Vector3(float const x_, float const y_, float const z_)
        : x(x_)
        , y(y_)
        , z(z_)
    {
    }
    constexpr explicit Vector3(float const scalar)
        : x(scalar)
        , y(scalar)
        , z(scalar)
    {
    }

    [[nodiscard]] constexpr float  operator[](std::size_t const i) const { return i == 0 ? x : (i == 1 ? y : z); }
    [[nodiscard]] constexpr float& operator[](std::size_t const i) { return i == 0 ? x : (i == 1 ? y : z); }

    [[nodiscard]] constexpr Vector3 operator+(Vector3 const& o) const { return {x + o.x, y + o.y, z + o.z}; }
    [[nodiscard]] constexpr Vector3 operator-(Vector3 const& o) const { return {x - o.x, y - o.y, z - o.z}; }
    [[nodiscard]] constexpr Vector3 operator*(float const s) const { return {x * s, y * s, z * s}; }
    [[nodiscard]] constexpr Vector3 operator/(float const s) const { return {x / s, y / s, z / s}; }
    [[nodiscard]] constexpr Vector3 operator-() const { return {-x, -y, -z}; }

    constexpr Vector3& operator+=(Vector3 const& o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    constexpr Vector3& operator-=(Vector3 const& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    constexpr Vector3& operator*=(float const s)
    {
        x *= s;
        y *= s;
        z *= s;
        return *this;
    }
    constexpr Vector3& operator/=(float const s)
    {
        x /= s;
        y /= s;
        z /= s;
        return *this;
    }

    [[nodiscard]] constexpr bool operator==(Vector3 const&) const = default;

    [[nodiscard]] constexpr float   dotProduct(Vector3 const& o) const { return x * o.x + y * o.y + z * o.z; }
    [[nodiscard]] constexpr Vector3 crossProduct(Vector3 const& o) const
    {
        return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x};
    }

    [[nodiscard]] constexpr float squaredLength() const { return dotProduct(*this); }
    [[nodiscard]] float           length() const { return std::sqrt(squaredLength()); }
    [[nodiscard]] constexpr float squaredDistance(Vector3 const& o) const { return (*this - o).squaredLength(); }
    [[nodiscard]] float           distance(Vector3 const& o) const { return (*this - o).length(); }

    /// Normalises in place and returns the previous length. A zero vector stays zero.
    float normalise()
    {
        float const len = length();
        if (len > 1e-8f)
        {
            *this /= len;
        }
        return len;
    }

    [[nodiscard]] Vector3 normalisedCopy() const
    {
        Vector3 copy = *this;
        copy.normalise();
        return copy;
    }

    /// Some unit vector perpendicular to this one.
    [[nodiscard]] Vector3 perpendicular() const
    {
        Vector3 result = crossProduct(Vector3(1.0f, 0.0f, 0.0f));
        if (result.squaredLength() < 1e-12f)
        {
            result = crossProduct(Vector3(0.0f, 1.0f, 0.0f));
        }
        return result.normalisedCopy();
    }

    static Vector3 const ZERO;
    static Vector3 const UNIT_X;
    static Vector3 const UNIT_Y;
    static Vector3 const UNIT_Z;
    static Vector3 const NEGATIVE_UNIT_X;
    static Vector3 const NEGATIVE_UNIT_Y;
    static Vector3 const NEGATIVE_UNIT_Z;
    static Vector3 const UNIT_SCALE;
};

inline Vector3 const Vector3::ZERO{0.0f, 0.0f, 0.0f};
inline Vector3 const Vector3::UNIT_X{1.0f, 0.0f, 0.0f};
inline Vector3 const Vector3::UNIT_Y{0.0f, 1.0f, 0.0f};
inline Vector3 const Vector3::UNIT_Z{0.0f, 0.0f, 1.0f};
inline Vector3 const Vector3::NEGATIVE_UNIT_X{-1.0f, 0.0f, 0.0f};
inline Vector3 const Vector3::NEGATIVE_UNIT_Y{0.0f, -1.0f, 0.0f};
inline Vector3 const Vector3::NEGATIVE_UNIT_Z{0.0f, 0.0f, -1.0f};
inline Vector3 const Vector3::UNIT_SCALE{1.0f, 1.0f, 1.0f};

[[nodiscard]] constexpr Vector3 operator*(float const s, Vector3 const& v)
{
    return v * s;
}

} // namespace rtc
