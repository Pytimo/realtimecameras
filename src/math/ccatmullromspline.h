#pragma once

#include "math/vector3.h"

#include <cstddef>
#include <vector>

namespace rtc {

/// Catmull-Rom spline through a set of control points, used for camera paths (rails,
/// dolly tracks and fly-throughs).
///
/// The default alpha of 0.5 gives the centripetal parameterisation, which never forms cusps
/// or self-intersections between control points. The spline is reparameterised by arc length
/// so cameras can move along it at a constant speed.
///
/// Two parameterisations are exposed:
///   * u in [0, segmentCount]: the curve passes through control point i at u == i.
///   * distance s in [0, length]: arc length from the first control point.
class CCatmullRomSpline
{
public:
    CCatmullRomSpline() = default;
    explicit CCatmullRomSpline(std::vector<Vector3> points, bool closed = false, float alpha = 0.5f);

    void setPoints(std::vector<Vector3> points, bool closed = false);

    [[nodiscard]] bool                        isValid() const { return mPoints.size() >= 2; }
    [[nodiscard]] bool                        isClosed() const { return mClosed; }
    [[nodiscard]] std::vector<Vector3> const& getPoints() const { return mPoints; }
    [[nodiscard]] std::size_t                 getSegmentCount() const;
    [[nodiscard]] float                       getLength() const { return mTableS.empty() ? 0.0f : mTableS.back(); }

    [[nodiscard]] Vector3 evaluate(float u) const;
    [[nodiscard]] Vector3 tangent(float u) const;

    [[nodiscard]] Vector3 evaluateAtDistance(float distance) const;
    [[nodiscard]] Vector3 tangentAtDistance(float distance) const;
    [[nodiscard]] float   parameterAtDistance(float distance) const;
    [[nodiscard]] float   distanceAtParameter(float u) const;

    /// Arc-length distance of the point on the spline closest to @p position.
    [[nodiscard]] float closestDistance(Vector3 const& position) const;

    /// Evenly spaced (in u) points along the curve, for drawing.
    [[nodiscard]] std::vector<Vector3> sample(std::size_t samplesPerSegment = 16) const;

private:
    [[nodiscard]] Vector3 controlPoint(std::ptrdiff_t index) const;
    [[nodiscard]] float   clampOrWrapParameter(float u) const;
    [[nodiscard]] float   clampOrWrapDistance(float distance) const;
    void                  rebuildArcLengthTable();

    static constexpr std::size_t kTableSamplesPerSegment = 48;

    std::vector<Vector3> mPoints;
    bool                 mClosed = false;
    float                mAlpha  = 0.5f;

    // Arc-length lookup table: parameter, cumulative distance and position per sample.
    std::vector<float>   mTableU;
    std::vector<float>   mTableS;
    std::vector<Vector3> mTableP;
};

} // namespace rtc
