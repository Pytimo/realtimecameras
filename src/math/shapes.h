#pragma once

#include "math/vector3.h"

#include <algorithm>
#include <array>
#include <limits>

namespace rtc {

/// An axis-aligned box. A default-constructed box is empty ("null") until points are merged.
class AxisAlignedBox
{
public:
    AxisAlignedBox() = default;
    AxisAlignedBox(Vector3 const& minimum, Vector3 const& maximum)
        : mMinimum(minimum)
        , mMaximum(maximum)
        , mNull(false)
    {
    }

    [[nodiscard]] bool           isNull() const { return mNull; }
    [[nodiscard]] Vector3 const& getMinimum() const { return mMinimum; }
    [[nodiscard]] Vector3 const& getMaximum() const { return mMaximum; }
    [[nodiscard]] Vector3        getSize() const { return mNull ? Vector3::ZERO : mMaximum - mMinimum; }
    [[nodiscard]] Vector3        getCenter() const { return mNull ? Vector3::ZERO : (mMinimum + mMaximum) * 0.5f; }

    [[nodiscard]] bool contains(Vector3 const& p) const
    {
        return !mNull && p.x >= mMinimum.x && p.x <= mMaximum.x && p.y >= mMinimum.y && p.y <= mMaximum.y &&
               p.z >= mMinimum.z && p.z <= mMaximum.z;
    }

    void merge(Vector3 const& p)
    {
        if (mNull)
        {
            mMinimum = mMaximum = p;
            mNull               = false;
            return;
        }
        mMinimum = Vector3(std::min(mMinimum.x, p.x), std::min(mMinimum.y, p.y), std::min(mMinimum.z, p.z));
        mMaximum = Vector3(std::max(mMaximum.x, p.x), std::max(mMaximum.y, p.y), std::max(mMaximum.z, p.z));
    }

    [[nodiscard]] std::array<Vector3, 8> getAllCorners() const
    {
        Vector3 const& lo = mMinimum;
        Vector3 const& hi = mMaximum;
        return {Vector3(lo.x, lo.y, lo.z), Vector3(hi.x, lo.y, lo.z), Vector3(hi.x, lo.y, hi.z),
                Vector3(lo.x, lo.y, hi.z), Vector3(lo.x, hi.y, lo.z), Vector3(hi.x, hi.y, lo.z),
                Vector3(hi.x, hi.y, hi.z), Vector3(lo.x, hi.y, hi.z)};
    }

private:
    Vector3 mMinimum;
    Vector3 mMaximum;
    bool    mNull = true;
};

class Sphere
{
public:
    Sphere() = default;
    Sphere(Vector3 const& centre, float const radius)
        : mCentre(centre)
        , mRadius(radius)
    {
    }

    [[nodiscard]] Vector3 const& getCenter() const { return mCentre; }
    [[nodiscard]] float          getRadius() const { return mRadius; }

private:
    Vector3 mCentre;
    float   mRadius = 1.0f;
};

} // namespace rtc
