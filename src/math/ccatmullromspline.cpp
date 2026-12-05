#include "math/ccatmullromspline.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace rtc {

//------------------------------------------------------------------------------------------
CCatmullRomSpline::CCatmullRomSpline(std::vector<Vector3> points, bool const closed, float const alpha)
    : mAlpha(alpha)
{
    setPoints(std::move(points), closed);
}
//------------------------------------------------------------------------------------------
void CCatmullRomSpline::setPoints(std::vector<Vector3> points, bool const closed)
{
    mPoints = std::move(points);
    mClosed = closed && mPoints.size() >= 3;
    rebuildArcLengthTable();
}
//------------------------------------------------------------------------------------------
std::size_t CCatmullRomSpline::getSegmentCount() const
{
    if (!isValid())
    {
        return 0;
    }
    return mClosed ? mPoints.size() : mPoints.size() - 1;
}
//------------------------------------------------------------------------------------------
Vector3 CCatmullRomSpline::controlPoint(std::ptrdiff_t const index) const
{
    auto const count = static_cast<std::ptrdiff_t>(mPoints.size());
    if (mClosed)
    {
        return mPoints[static_cast<std::size_t>(((index % count) + count) % count)];
    }
    // Open spline: extrapolate phantom end points so the curve reaches the first and last points.
    if (index < 0)
    {
        return mPoints[0] * 2.0f - mPoints[1];
    }
    if (index >= count)
    {
        return mPoints[static_cast<std::size_t>(count - 1)] * 2.0f - mPoints[static_cast<std::size_t>(count - 2)];
    }
    return mPoints[static_cast<std::size_t>(index)];
}
//------------------------------------------------------------------------------------------
float CCatmullRomSpline::clampOrWrapParameter(float const u) const
{
    auto const range = static_cast<float>(getSegmentCount());
    if (mClosed)
    {
        float wrapped = std::fmod(u, range);
        return wrapped < 0.0f ? wrapped + range : wrapped;
    }
    return std::clamp(u, 0.0f, range);
}
//------------------------------------------------------------------------------------------
float CCatmullRomSpline::clampOrWrapDistance(float const distance) const
{
    float const length = getLength();
    if (length <= 0.0f)
    {
        return 0.0f;
    }
    if (mClosed)
    {
        float wrapped = std::fmod(distance, length);
        return wrapped < 0.0f ? wrapped + length : wrapped;
    }
    return std::clamp(distance, 0.0f, length);
}
//------------------------------------------------------------------------------------------
Vector3 CCatmullRomSpline::evaluate(float u) const
{
    if (mPoints.empty())
    {
        return Vector3::ZERO;
    }
    if (!isValid())
    {
        return mPoints.front();
    }

    u                       = clampOrWrapParameter(u);
    auto const segmentCount = static_cast<std::ptrdiff_t>(getSegmentCount());
    auto       segment      = static_cast<std::ptrdiff_t>(std::floor(u));
    segment                 = std::min(segment, segmentCount - 1);
    float const localT      = u - static_cast<float>(segment);

    Vector3 const p0 = controlPoint(segment - 1);
    Vector3 const p1 = controlPoint(segment);
    Vector3 const p2 = controlPoint(segment + 1);
    Vector3 const p3 = controlPoint(segment + 2);

    // Barry-Goldman pyramidal formulation with non-uniform knots.
    auto knot = [this](float const previous, Vector3 const& a, Vector3 const& b) {
        float const step = std::pow(a.distance(b), mAlpha);
        return previous + std::max(step, 1e-4f);
    };
    float const t0 = 0.0f;
    float const t1 = knot(t0, p0, p1);
    float const t2 = knot(t1, p1, p2);
    float const t3 = knot(t2, p2, p3);
    float const t  = t1 + (t2 - t1) * localT;

    Vector3 const a1 = p0 * ((t1 - t) / (t1 - t0)) + p1 * ((t - t0) / (t1 - t0));
    Vector3 const a2 = p1 * ((t2 - t) / (t2 - t1)) + p2 * ((t - t1) / (t2 - t1));
    Vector3 const a3 = p2 * ((t3 - t) / (t3 - t2)) + p3 * ((t - t2) / (t3 - t2));
    Vector3 const b1 = a1 * ((t2 - t) / (t2 - t0)) + a2 * ((t - t0) / (t2 - t0));
    Vector3 const b2 = a2 * ((t3 - t) / (t3 - t1)) + a3 * ((t - t1) / (t3 - t1));
    return b1 * ((t2 - t) / (t2 - t1)) + b2 * ((t - t1) / (t2 - t1));
}
//------------------------------------------------------------------------------------------
Vector3 CCatmullRomSpline::tangent(float const u) const
{
    if (!isValid())
    {
        return Vector3::NEGATIVE_UNIT_Z;
    }
    float constexpr h   = 1e-3f;
    auto const    range = static_cast<float>(getSegmentCount());
    float const   a     = mClosed ? u - h : std::max(0.0f, u - h);
    float const   b     = mClosed ? u + h : std::min(range, u + h);
    Vector3 const delta = evaluate(b) - evaluate(a);
    return delta.squaredLength() > 1e-12f ? delta.normalisedCopy() : Vector3::NEGATIVE_UNIT_Z;
}
//------------------------------------------------------------------------------------------
void CCatmullRomSpline::rebuildArcLengthTable()
{
    mTableU.clear();
    mTableS.clear();
    mTableP.clear();
    if (!isValid())
    {
        return;
    }

    std::size_t const sampleCount = getSegmentCount() * kTableSamplesPerSegment;
    mTableU.reserve(sampleCount + 1);
    mTableS.reserve(sampleCount + 1);
    mTableP.reserve(sampleCount + 1);

    float   distance = 0.0f;
    Vector3 previous = evaluate(0.0f);
    for (std::size_t i = 0; i <= sampleCount; ++i)
    {
        float const   u        = static_cast<float>(i) / static_cast<float>(kTableSamplesPerSegment);
        Vector3 const position = (i == sampleCount && mClosed) ? mPoints.front() : evaluate(u);
        distance += previous.distance(position);
        previous = position;
        mTableU.push_back(u);
        mTableS.push_back(distance);
        mTableP.push_back(position);
    }
}
//------------------------------------------------------------------------------------------
float CCatmullRomSpline::parameterAtDistance(float distance) const
{
    if (mTableS.size() < 2)
    {
        return 0.0f;
    }
    distance         = clampOrWrapDistance(distance);
    auto const upper = std::lower_bound(mTableS.begin(), mTableS.end(), distance);
    if (upper == mTableS.begin())
    {
        return mTableU.front();
    }
    if (upper == mTableS.end())
    {
        return mTableU.back();
    }
    auto const  index = static_cast<std::size_t>(upper - mTableS.begin());
    float const s0    = mTableS[index - 1];
    float const s1    = mTableS[index];
    float const blend = s1 > s0 ? (distance - s0) / (s1 - s0) : 0.0f;
    return mTableU[index - 1] + (mTableU[index] - mTableU[index - 1]) * blend;
}
//------------------------------------------------------------------------------------------
float CCatmullRomSpline::distanceAtParameter(float u) const
{
    if (mTableU.size() < 2)
    {
        return 0.0f;
    }
    u                = clampOrWrapParameter(u);
    auto const upper = std::lower_bound(mTableU.begin(), mTableU.end(), u);
    if (upper == mTableU.begin())
    {
        return 0.0f;
    }
    if (upper == mTableU.end())
    {
        return mTableS.back();
    }
    auto const  index = static_cast<std::size_t>(upper - mTableU.begin());
    float const u0    = mTableU[index - 1];
    float const u1    = mTableU[index];
    float const blend = u1 > u0 ? (u - u0) / (u1 - u0) : 0.0f;
    return mTableS[index - 1] + (mTableS[index] - mTableS[index - 1]) * blend;
}
//------------------------------------------------------------------------------------------
Vector3 CCatmullRomSpline::evaluateAtDistance(float const distance) const
{
    return evaluate(parameterAtDistance(distance));
}
//------------------------------------------------------------------------------------------
Vector3 CCatmullRomSpline::tangentAtDistance(float const distance) const
{
    return tangent(parameterAtDistance(distance));
}
//------------------------------------------------------------------------------------------
float CCatmullRomSpline::closestDistance(Vector3 const& position) const
{
    if (mTableP.empty())
    {
        return 0.0f;
    }

    // Coarse search over the cached samples...
    std::size_t best           = 0;
    float       bestDistanceSq = std::numeric_limits<float>::max();
    for (std::size_t i = 0; i < mTableP.size(); ++i)
    {
        float const d = mTableP[i].squaredDistance(position);
        if (d < bestDistanceSq)
        {
            bestDistanceSq = d;
            best           = i;
        }
    }

    // ...then refine between the neighbouring samples with a ternary search.
    float lo = mTableU[best > 0 ? best - 1 : best];
    float hi = mTableU[best + 1 < mTableU.size() ? best + 1 : best];
    for (int iteration = 0; iteration < 24; ++iteration)
    {
        float const m1 = lo + (hi - lo) / 3.0f;
        float const m2 = hi - (hi - lo) / 3.0f;
        if (evaluate(m1).squaredDistance(position) < evaluate(m2).squaredDistance(position))
        {
            hi = m2;
        }
        else
        {
            lo = m1;
        }
    }
    return distanceAtParameter(0.5f * (lo + hi));
}
//------------------------------------------------------------------------------------------
std::vector<Vector3> CCatmullRomSpline::sample(std::size_t const samplesPerSegment) const
{
    std::vector<Vector3> points;
    if (!isValid() || samplesPerSegment == 0)
    {
        return points;
    }
    std::size_t const count = getSegmentCount() * samplesPerSegment;
    points.reserve(count + 1);
    for (std::size_t i = 0; i <= count; ++i)
    {
        points.push_back(evaluate(static_cast<float>(i) / static_cast<float>(samplesPerSegment)));
    }
    return points;
}

} // namespace rtc
