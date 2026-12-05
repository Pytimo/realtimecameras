#include "collision/ccollisionworld.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rtc {

namespace {

/// Slab test. Returns the entry distance and the face normal hit, or nothing if the ray
/// misses or starts inside the box.
std::optional<SRayHit> rayBox(Vector3 const& origin, Vector3 const& direction, Vector3 const& boxMin,
                              Vector3 const& boxMax)
{
    float tEnter    = -std::numeric_limits<float>::infinity();
    float tExit     = std::numeric_limits<float>::infinity();
    int   enterAxis = -1;
    float enterSign = 0.0f;

    for (int axis = 0; axis < 3; ++axis)
    {
        float const o = origin[axis];
        float const d = direction[axis];
        if (std::abs(d) < 1e-8f)
        {
            if (o < boxMin[axis] || o > boxMax[axis])
            {
                return std::nullopt;
            }
            continue;
        }
        float t0   = (boxMin[axis] - o) / d;
        float t1   = (boxMax[axis] - o) / d;
        float sign = -1.0f; // entering through the min face, whose normal points down the axis
        if (t0 > t1)
        {
            std::swap(t0, t1);
            sign = 1.0f;
        }
        if (t0 > tEnter)
        {
            tEnter    = t0;
            enterAxis = axis;
            enterSign = sign;
        }
        tExit = std::min(tExit, t1);
        if (tEnter > tExit)
        {
            return std::nullopt;
        }
    }

    if (tEnter < 0.0f || enterAxis < 0)
    {
        return std::nullopt; // behind the origin, or the origin is inside the box
    }

    SRayHit hit;
    hit.distance          = tEnter;
    hit.point             = origin + direction * tEnter;
    hit.normal            = Vector3::ZERO;
    hit.normal[enterAxis] = enterSign;
    return hit;
}

} // namespace
//------------------------------------------------------------------------------------------
std::optional<SRayHit> CAabbCollisionWorld::sphereCast(Vector3 const& origin, Vector3 const& direction,
                                                       float const maxDistance, float const radius) const
{
    std::optional<SRayHit> closest;
    Vector3 const          grow(radius);
    for (AxisAlignedBox const& box : mBoxes)
    {
        auto hit = rayBox(origin, direction, box.getMinimum() - grow, box.getMaximum() + grow);
        if (hit && hit->distance <= maxDistance && (!closest || hit->distance < closest->distance))
        {
            closest = hit;
        }
    }
    return closest;
}
//------------------------------------------------------------------------------------------
Vector3 CAabbCollisionWorld::resolveCylinder(Vector3 const& position, float const radius, float const height) const
{
    Vector3 resolved = position;
    // A couple of passes settles corners where two boxes meet.
    for (int pass = 0; pass < 2; ++pass)
    {
        for (AxisAlignedBox const& box : mBoxes)
        {
            Vector3 const& lo = box.getMinimum();
            Vector3 const& hi = box.getMaximum();
            if (hi.y <= resolved.y || lo.y >= resolved.y + height)
            {
                continue;
            }

            float const closestX = std::clamp(resolved.x, lo.x, hi.x);
            float const closestZ = std::clamp(resolved.z, lo.z, hi.z);
            float const dx       = resolved.x - closestX;
            float const dz       = resolved.z - closestZ;
            float const distSq   = dx * dx + dz * dz;

            if (distSq > radius * radius)
            {
                continue;
            }

            if (distSq > 1e-10f)
            {
                float const dist = std::sqrt(distSq);
                float const push = radius - dist;
                resolved.x += dx / dist * push;
                resolved.z += dz / dist * push;
            }
            else
            {
                // Centre is inside the box footprint: leave through the nearest side.
                float const left  = resolved.x - lo.x;
                float const right = hi.x - resolved.x;
                float const back  = resolved.z - lo.z;
                float const front = hi.z - resolved.z;
                float const best  = std::min({left, right, back, front});
                if (best == left)
                {
                    resolved.x = lo.x - radius;
                }
                else if (best == right)
                {
                    resolved.x = hi.x + radius;
                }
                else if (best == back)
                {
                    resolved.z = lo.z - radius;
                }
                else
                {
                    resolved.z = hi.z + radius;
                }
            }
        }
    }
    return resolved;
}

} // namespace rtc
