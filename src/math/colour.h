#pragma once

namespace rtc {

/// A linear RGBA colour, used for debug drawing and viewport backgrounds.
struct ColourValue
{
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;

    constexpr ColourValue() = default;
    constexpr ColourValue(float const r_, float const g_, float const b_, float const a_ = 1.0f)
        : r(r_)
        , g(g_)
        , b(b_)
        , a(a_)
    {
    }

    [[nodiscard]] constexpr ColourValue operator*(float const s) const { return {r * s, g * s, b * s, a * s}; }
    [[nodiscard]] constexpr bool        operator==(ColourValue const&) const = default;

    static ColourValue const White;
    static ColourValue const Black;
};

inline ColourValue const ColourValue::White{1.0f, 1.0f, 1.0f, 1.0f};
inline ColourValue const ColourValue::Black{0.0f, 0.0f, 0.0f, 1.0f};

} // namespace rtc
