#pragma once

#include "math/shapes.h"
#include "math/colour.h"
#include "math/vector3.h"

#include <span>

namespace rtc {

struct SCameraState;

/// Line-drawing sink for visualising camera internals (rays, splines, volumes, frustums).
/// The camera library only describes what to draw; the application decides how.
class IDebugDraw
{
public:
    virtual ~IDebugDraw() = default;

    virtual void line(Vector3 const& from, Vector3 const& to, ColourValue const& colour) = 0;

    // Shapes built from line().
    void cross(Vector3 const& centre, float size, ColourValue const& colour);
    void box(AxisAlignedBox const& box, ColourValue const& colour);
    void circle(Vector3 const& centre, Vector3 const& normal, float radius, ColourValue const& colour,
                int segments = 32);
    void sphere(Vector3 const& centre, float radius, ColourValue const& colour, int segments = 24);
    void polyline(std::span<Vector3 const> points, ColourValue const& colour, bool closed = false);
    void arrow(Vector3 const& from, Vector3 const& to, ColourValue const& colour);

    /// Draws the view frustum of a perspective camera.
    void frustum(SCameraState const& state, float aspectRatio, float nearDistance, float farDistance,
                 ColourValue const& colour);
};

} // namespace rtc
