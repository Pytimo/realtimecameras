#include "debug/idebugdraw.h"

#include "camera/scamerastate.h"
#include "math/rtc_math.h"

#include <array>
#include <cmath>

namespace rtc {

//------------------------------------------------------------------------------------------
void IDebugDraw::cross(Vector3 const& centre, float const size, ColourValue const& colour)
{
    float const h = size * 0.5f;
    line(centre - Vector3(h, 0, 0), centre + Vector3(h, 0, 0), colour);
    line(centre - Vector3(0, h, 0), centre + Vector3(0, h, 0), colour);
    line(centre - Vector3(0, 0, h), centre + Vector3(0, 0, h), colour);
}
//------------------------------------------------------------------------------------------
void IDebugDraw::box(AxisAlignedBox const& aabb, ColourValue const& colour)
{
    if (aabb.isNull())
    {
        return;
    }
    Vector3 const&               lo = aabb.getMinimum();
    Vector3 const&               hi = aabb.getMaximum();
    std::array<Vector3, 8> const c{
        Vector3(lo.x, lo.y, lo.z), Vector3(hi.x, lo.y, lo.z), Vector3(hi.x, lo.y, hi.z), Vector3(lo.x, lo.y, hi.z),
        Vector3(lo.x, hi.y, lo.z), Vector3(hi.x, hi.y, lo.z), Vector3(hi.x, hi.y, hi.z), Vector3(lo.x, hi.y, hi.z),
    };
    for (int i = 0; i < 4; ++i)
    {
        line(c[i], c[(i + 1) % 4], colour);         // bottom
        line(c[i + 4], c[(i + 1) % 4 + 4], colour); // top
        line(c[i], c[i + 4], colour);               // sides
    }
}
//------------------------------------------------------------------------------------------
void IDebugDraw::circle(Vector3 const& centre, Vector3 const& normal, float const radius, ColourValue const& colour,
                        int const segments)
{
    Vector3 const n        = normal.normalisedCopy();
    Vector3 const u        = n.perpendicular();
    Vector3 const v        = n.crossProduct(u);
    Vector3       previous = centre + u * radius;
    for (int i = 1; i <= segments; ++i)
    {
        float const   angle = math::kTwoPi * static_cast<float>(i) / static_cast<float>(segments);
        Vector3 const next  = centre + (u * std::cos(angle) + v * std::sin(angle)) * radius;
        line(previous, next, colour);
        previous = next;
    }
}
//------------------------------------------------------------------------------------------
void IDebugDraw::sphere(Vector3 const& centre, float const radius, ColourValue const& colour, int const segments)
{
    circle(centre, Vector3::UNIT_X, radius, colour, segments);
    circle(centre, Vector3::UNIT_Y, radius, colour, segments);
    circle(centre, Vector3::UNIT_Z, radius, colour, segments);
}
//------------------------------------------------------------------------------------------
void IDebugDraw::polyline(std::span<Vector3 const> const points, ColourValue const& colour, bool const closed)
{
    for (std::size_t i = 1; i < points.size(); ++i)
    {
        line(points[i - 1], points[i], colour);
    }
    if (closed && points.size() > 2)
    {
        line(points.back(), points.front(), colour);
    }
}
//------------------------------------------------------------------------------------------
void IDebugDraw::arrow(Vector3 const& from, Vector3 const& to, ColourValue const& colour)
{
    line(from, to, colour);
    Vector3 const direction = to - from;
    float const   length    = direction.length();
    if (length < 1e-4f)
    {
        return;
    }
    Vector3 const d    = direction / length;
    Vector3 const side = d.perpendicular() * (length * 0.08f);
    Vector3 const back = to - d * (length * 0.15f);
    line(to, back + side, colour);
    line(to, back - side, colour);
}
//------------------------------------------------------------------------------------------
void IDebugDraw::frustum(SCameraState const& state, float const aspectRatio, float const nearDistance,
                         float const farDistance, ColourValue const& colour)
{
    float const   tanHalfFov = std::tan(state.fovY.valueRadians() * 0.5f);
    Vector3 const forward    = state.forward();
    Vector3 const right      = state.right();
    Vector3 const up         = state.up();

    auto corners = [&](float const distance) {
        float const   halfHeight = tanHalfFov * distance;
        float const   halfWidth  = halfHeight * aspectRatio;
        Vector3 const centre     = state.position + forward * distance;
        return std::array<Vector3, 4>{
            centre - right * halfWidth + up * halfHeight,
            centre + right * halfWidth + up * halfHeight,
            centre + right * halfWidth - up * halfHeight,
            centre - right * halfWidth - up * halfHeight,
        };
    };

    auto const nearCorners = corners(nearDistance);
    auto const farCorners  = corners(farDistance);
    for (int i = 0; i < 4; ++i)
    {
        line(nearCorners[i], nearCorners[(i + 1) % 4], colour);
        line(farCorners[i], farCorners[(i + 1) % 4], colour);
        line(state.position, farCorners[i], colour);
    }
    // Mark "up" so the frustum's roll is readable from any angle.
    float const markerHeight = tanHalfFov * farDistance;
    line(farCorners[0], state.position + forward * farDistance + up * markerHeight * 1.3f, colour);
    line(farCorners[1], state.position + forward * farDistance + up * markerHeight * 1.3f, colour);
}

} // namespace rtc
