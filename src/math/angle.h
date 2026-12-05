#pragma once

#include <compare>

namespace rtc {

/// An angle. Stored in radians; constructed explicitly from either unit so the unit is always
/// visible at the call site: Angle::degrees(60), Angle::radians(1.2f).
class Angle
{
public:
    constexpr Angle() = default;

    [[nodiscard]] static constexpr Angle radians(float const value) { return Angle(value); }
    [[nodiscard]] static constexpr Angle degrees(float const value) { return Angle(value * kRadiansPerDegree); }

    [[nodiscard]] constexpr float valueRadians() const { return mRadians; }
    [[nodiscard]] constexpr float valueDegrees() const { return mRadians / kRadiansPerDegree; }

    [[nodiscard]] constexpr Angle operator+(Angle const o) const { return Angle(mRadians + o.mRadians); }
    [[nodiscard]] constexpr Angle operator-(Angle const o) const { return Angle(mRadians - o.mRadians); }
    [[nodiscard]] constexpr Angle operator*(float const s) const { return Angle(mRadians * s); }
    [[nodiscard]] constexpr Angle operator/(float const s) const { return Angle(mRadians / s); }
    [[nodiscard]] constexpr Angle operator-() const { return Angle(-mRadians); }

    [[nodiscard]] constexpr auto operator<=>(Angle const&) const = default;

private:
    static constexpr float kRadiansPerDegree = 3.14159265358979323846f / 180.0f;

    constexpr explicit Angle(float const radians)
        : mRadians(radians)
    {
    }

    float mRadians = 0.0f;
};

} // namespace rtc
