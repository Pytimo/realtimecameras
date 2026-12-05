#pragma once

#include "math/shapes.h"
#include "math/vector3.h"

#include <optional>
#include <vector>

namespace rtc {

struct SRayHit
{
    float   distance = 0.0f;
    Vector3 point    = Vector3::ZERO;
    Vector3 normal   = Vector3::UNIT_Y;
};

/// The queries cameras need from the game's collision system. Cameras use these to avoid
/// ending up inside geometry or behind walls that would hide their subject.
class ICollisionWorld
{
public:
    virtual ~ICollisionWorld() = default;

    /// Sweeps a sphere of @p radius from @p origin along unit @p direction. Returns the first
    /// hit within @p maxDistance.
    [[nodiscard]] virtual std::optional<SRayHit> sphereCast(Vector3 const& origin, Vector3 const& direction,
                                                            float maxDistance, float radius) const = 0;
};

/// A collision world made of axis-aligned boxes. Enough for the demos, and a template for
/// wrapping a real physics engine.
class CAabbCollisionWorld final : public ICollisionWorld
{
public:
    void                                             addBox(AxisAlignedBox const& box) { mBoxes.push_back(box); }
    void                                             clear() { mBoxes.clear(); }
    [[nodiscard]] std::vector<AxisAlignedBox> const& getBoxes() const { return mBoxes; }

    /// Sphere cast approximated by a ray against boxes grown by the radius (exact on faces,
    /// slightly conservative at edges and corners). Boxes containing the origin are ignored.
    [[nodiscard]] std::optional<SRayHit> sphereCast(Vector3 const& origin, Vector3 const& direction, float maxDistance,
                                                    float radius) const override;

    /// Pushes a vertical cylinder at @p position out of every box it overlaps (XZ plane only).
    /// Boxes entirely above @p position.y + @p height or below @p position.y are ignored.
    [[nodiscard]] Vector3 resolveCylinder(Vector3 const& position, float radius, float height) const;

private:
    std::vector<AxisAlignedBox> mBoxes;
};

} // namespace rtc
