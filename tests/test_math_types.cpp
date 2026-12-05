#include "rtc_test.h"

#include "math/angle.h"
#include "math/colour.h"
#include "math/quaternion.h"
#include "math/rtc_math.h"
#include "math/shapes.h"
#include "math/vector3.h"

// The camera system's own math types replace OGRE's, so they get their own checks.

using namespace rtc;

RTC_TEST(vector_arithmetic_and_products)
{
    Vector3 const a(1, 2, 3);
    Vector3 const b(-4, 5, 0.5f);
    RTC_CHECK_VEC_NEAR(a + b, Vector3(-3, 7, 3.5f), 1e-6f);
    RTC_CHECK_VEC_NEAR(a - b, Vector3(5, -3, 2.5f), 1e-6f);
    RTC_CHECK_VEC_NEAR(a * 2.0f, 2.0f * a, 1e-6f);
    RTC_CHECK_NEAR(a.dotProduct(b), -4 + 10 + 1.5, 1e-6);
    RTC_CHECK_VEC_NEAR(Vector3::UNIT_X.crossProduct(Vector3::UNIT_Y), Vector3::UNIT_Z, 1e-6f); // right-handed
    RTC_CHECK_NEAR(Vector3(3, 4, 0).length(), 5.0, 1e-6);
    RTC_CHECK_NEAR(a.distance(b), (a - b).length(), 1e-6);
    RTC_CHECK_VEC_NEAR(Vector3(0, 0, 9).normalisedCopy(), Vector3::UNIT_Z, 1e-6f);
    RTC_CHECK_VEC_NEAR(Vector3::ZERO.normalisedCopy(), Vector3::ZERO, 0.0f);

    for (Vector3 const& v : {Vector3::UNIT_X, Vector3(1, 1, 0), Vector3(0.2f, -3, 7)})
    {
        Vector3 const p = v.perpendicular();
        RTC_CHECK_NEAR(p.dotProduct(v), 0.0, 1e-5);
        RTC_CHECK_NEAR(p.length(), 1.0, 1e-5);
    }

    Vector3 c = a;
    c[1]      = 9.0f;
    RTC_CHECK(c == Vector3(1, 9, 3));
}

RTC_TEST(angles_convert_between_units)
{
    RTC_CHECK_NEAR(Angle::degrees(180.0f).valueRadians(), math::kPi, 1e-6);
    RTC_CHECK_NEAR(Angle::radians(math::kPi * 0.5f).valueDegrees(), 90.0, 1e-4);
    RTC_CHECK_NEAR((Angle::degrees(30.0f) + Angle::degrees(15.0f)).valueDegrees(), 45.0, 1e-4);
    RTC_CHECK_NEAR((Angle::degrees(30.0f) * 2.0f).valueDegrees(), 60.0, 1e-4);
    RTC_CHECK(Angle::degrees(10.0f) < Angle::degrees(20.0f));
}

RTC_TEST(quaternions_rotate_right_handed)
{
    // +90 degrees about +Y turns +X into -Z and -Z into -X.
    Quaternion const yaw(Angle::degrees(90.0f), Vector3::UNIT_Y);
    RTC_CHECK_VEC_NEAR(yaw * Vector3::UNIT_X, Vector3::NEGATIVE_UNIT_Z, 1e-6f);
    RTC_CHECK_VEC_NEAR(yaw * Vector3::NEGATIVE_UNIT_Z, Vector3::NEGATIVE_UNIT_X, 1e-6f);

    // Composition applies the right-hand rotation first.
    Quaternion const pitch(Angle::degrees(90.0f), Vector3::UNIT_X);
    Vector3 const    v(0.3f, -0.2f, 0.9f);
    RTC_CHECK_VEC_NEAR((yaw * pitch) * v, yaw * (pitch * v), 1e-5f);

    RTC_CHECK_VEC_NEAR(yaw.Inverse() * (yaw * v), v, 1e-5f);
    RTC_CHECK_NEAR(yaw.Norm(), 1.0, 1e-6);
    RTC_CHECK_VEC_NEAR(Quaternion::IDENTITY * v, v, 0.0f);
}

RTC_TEST(quaternion_from_axes_round_trips)
{
    Quaternion const original = Quaternion(Angle::degrees(37.0f), Vector3(1, 2, -1).normalisedCopy()) *
                                Quaternion(Angle::degrees(-120.0f), Vector3::UNIT_Y);
    Quaternion const rebuilt(original * Vector3::UNIT_X, original * Vector3::UNIT_Y, original * Vector3::UNIT_Z);
    for (Vector3 const& v : {Vector3::UNIT_X, Vector3::UNIT_Y, Vector3(0.4f, -0.7f, 0.2f)})
    {
        RTC_CHECK_VEC_NEAR(rebuilt * v, original * v, 1e-5f);
    }

    // All four branches of the matrix conversion (trace sign, largest diagonal element).
    for (Vector3 const& axis : {Vector3::UNIT_X, Vector3::UNIT_Y, Vector3::UNIT_Z})
    {
        Quaternion const half(Angle::degrees(180.0f), axis);
        Quaternion const fromAxes(half * Vector3::UNIT_X, half * Vector3::UNIT_Y, half * Vector3::UNIT_Z);
        RTC_CHECK_VEC_NEAR(fromAxes * Vector3(1, 2, 3), half * Vector3(1, 2, 3), 1e-5f);
    }
}

RTC_TEST(quaternion_slerp_takes_the_short_way)
{
    Quaternion const a(Angle::degrees(10.0f), Vector3::UNIT_Y);
    Quaternion const b(Angle::degrees(100.0f), Vector3::UNIT_Y);
    Quaternion const mid = Quaternion::Slerp(0.5f, a, b, true);
    RTC_CHECK_VEC_NEAR(mid * Vector3::UNIT_X, Quaternion(Angle::degrees(55.0f), Vector3::UNIT_Y) * Vector3::UNIT_X,
                       1e-5f);
    RTC_CHECK_VEC_NEAR(Quaternion::Slerp(0.0f, a, b, true) * Vector3::UNIT_Z, a * Vector3::UNIT_Z, 1e-5f);
    RTC_CHECK_VEC_NEAR(Quaternion::Slerp(1.0f, a, b, true) * Vector3::UNIT_Z, b * Vector3::UNIT_Z, 1e-5f);

    // -b is the same rotation; the shortest path still goes the short way.
    Quaternion const shortWay = Quaternion::Slerp(0.5f, a, -b, true);
    RTC_CHECK_VEC_NEAR(shortWay * Vector3::UNIT_X, mid * Vector3::UNIT_X, 1e-5f);
}

RTC_TEST(boxes_and_spheres)
{
    AxisAlignedBox box;
    RTC_CHECK(box.isNull());
    RTC_CHECK(!box.contains(Vector3::ZERO));
    box.merge(Vector3(1, 2, 3));
    box.merge(Vector3(-1, 0, 5));
    RTC_CHECK(!box.isNull());
    RTC_CHECK_VEC_NEAR(box.getMinimum(), Vector3(-1, 0, 3), 0.0f);
    RTC_CHECK_VEC_NEAR(box.getMaximum(), Vector3(1, 2, 5), 0.0f);
    RTC_CHECK_VEC_NEAR(box.getCenter(), Vector3(0, 1, 4), 1e-6f);
    RTC_CHECK_VEC_NEAR(box.getSize(), Vector3(2, 2, 2), 1e-6f);
    RTC_CHECK(box.contains(Vector3(0, 1, 4)));
    RTC_CHECK(!box.contains(Vector3(0, 1, 6)));
    RTC_CHECK(box.getAllCorners().size() == 8);

    Sphere const sphere(Vector3(1, 1, 1), 2.0f);
    RTC_CHECK_NEAR(sphere.getRadius(), 2.0, 0.0);
    RTC_CHECK_VEC_NEAR(sphere.getCenter(), Vector3(1, 1, 1), 0.0f);

    RTC_CHECK(ColourValue(1, 0.5f, 0.25f) * 0.5f == ColourValue(0.5f, 0.25f, 0.125f, 0.5f));
}
