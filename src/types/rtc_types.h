#pragma once

#include <cstdint>

namespace rtc {

using TViewportHandle = std::uint32_t;
using TCameraId       = std::uint32_t;

inline constexpr TViewportHandle kInvalidViewportHandle = 0;
inline constexpr TCameraId       kInvalidCameraId       = 0;

/// Returns a mask with only @p bitPosition set.
constexpr std::uint32_t RTC_SET_BIT(unsigned int const bitPosition)
{
    return 1u << bitPosition;
}

/// Viewport rectangle in normalised window coordinates (0..1, origin top-left).
struct SViewportInfo
{
    constexpr SViewportInfo() = default;
    constexpr SViewportInfo(float const _left, float const _top, float const _width, float const _height)
        : left(_left)
        , top(_top)
        , width(_width)
        , height(_height)
    {
    }

    bool operator==(SViewportInfo const&) const = default;

    float left   = 0.0f;
    float top    = 0.0f;
    float width  = 1.0f;
    float height = 1.0f;
};

} // namespace rtc
