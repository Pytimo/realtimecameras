#include "rtc_test.h"

#include <algorithm>
#include <string>

#include "math/ccatmullromspline.h"
#include "math/rtc_math.h"

using namespace rtc;
using namespace rtc::math;

namespace {
constexpr float kDegToRad = kPi / 180.0f;
}

RTC_TEST(damp_is_frame_rate_independent)
{
    float const oneStep  = damp(0.0f, 10.0f, 5.0f, 0.2f);
    float const twoSteps = damp(damp(0.0f, 10.0f, 5.0f, 0.1f), 10.0f, 5.0f, 0.1f);
    RTC_CHECK_NEAR(oneStep, twoSteps, 1e-4);
    RTC_CHECK(oneStep > 0.0f && oneStep < 10.0f);
}

RTC_TEST(smooth_damp_converges_without_overshoot)
{
    float value    = 0.0f;
    float velocity = 0.0f;
    float maximum  = 0.0f;
    for (int i = 0; i < 180; ++i)
    {
        value   = smoothDamp(value, 10.0f, velocity, 0.5f, 1.0f / 60.0f);
        maximum = std::max(maximum, value);
    }
    RTC_CHECK_NEAR(value, 10.0f, 0.01);
    RTC_CHECK(maximum <= 10.0f + 1e-4f);

    Vector3       position       = Vector3::ZERO;
    Vector3       vectorVelocity = Vector3::ZERO;
    Vector3 const target(3.0f, -4.0f, 12.0f);
    for (int i = 0; i < 240; ++i)
    {
        position = smoothDamp(position, target, vectorVelocity, 0.4f, 1.0f / 60.0f);
    }
    RTC_CHECK_VEC_NEAR(position, target, 0.01f);
}

RTC_TEST(smooth_damp_ignores_zero_time_step)
{
    float velocity = 3.0f;
    RTC_CHECK_NEAR(smoothDamp(1.0f, 5.0f, velocity, 0.3f, 0.0f), 1.0f, 1e-6);
}

RTC_TEST(easings_start_at_zero_and_end_at_one)
{
    for (EEasing const easing : allEasings())
    {
        RTC_CHECK_NEAR(ease(easing, 0.0f), 0.0f, 1e-5);
        RTC_CHECK_NEAR(ease(easing, 1.0f), 1.0f, 1e-5);
        RTC_CHECK(std::string(toString(easing)) != "Unknown");
    }
    RTC_CHECK_NEAR(ease(EEasing::Linear, 0.25f), 0.25f, 1e-6);
    RTC_CHECK_NEAR(ease(EEasing::SmoothStep, 0.5f), 0.5f, 1e-6);
    RTC_CHECK(ease(EEasing::EaseOutBack, 0.8f) > 1.0f); // overshoots
}

RTC_TEST(angles_wrap_and_take_the_short_way_round)
{
    RTC_CHECK_NEAR(wrapAngle(0.5f), 0.5f, 1e-6);
    RTC_CHECK_NEAR(std::abs(wrapAngle(3.0f * kPi)), kPi, 1e-4);
    RTC_CHECK_NEAR(wrapAngle(-0.5f - kTwoPi), -0.5f, 1e-5);
    RTC_CHECK_NEAR(angleDelta(170.0f * kDegToRad, -170.0f * kDegToRad), 20.0f * kDegToRad, 1e-5);
    RTC_CHECK_NEAR(angleDelta(-170.0f * kDegToRad, 170.0f * kDegToRad), -20.0f * kDegToRad, 1e-5);

    float const halfWay = dampAngle(170.0f * kDegToRad, -170.0f * kDegToRad, 1000.0f, 1.0f);
    RTC_CHECK_NEAR(std::abs(angleDelta(halfWay, -170.0f * kDegToRad)), 0.0f, 1e-4);
}

RTC_TEST(look_rotation_points_the_camera_forward)
{
    Vector3 const directions[] = {
        Vector3(0, 0, -1), Vector3(1, 0, 0),     Vector3(-3, 2, 5),
        Vector3(0, -1, 0), Vector3(0, 1, 0.01f), Vector3(0.2f, -0.9f, 0.1f),
    };
    for (Vector3 const& direction : directions)
    {
        Quaternion const q = lookRotation(direction);
        RTC_CHECK_VEC_NEAR(q * Vector3::NEGATIVE_UNIT_Z, direction.normalisedCopy(), 1e-4f);
        RTC_CHECK_NEAR(q.Norm(), 1.0f, 1e-4);
    }
    // No roll for a non-vertical direction: the camera's right vector stays horizontal.
    Quaternion const q = lookRotation(Vector3(-3, 2, 5));
    RTC_CHECK_NEAR((q * Vector3::UNIT_X).y, 0.0f, 1e-5);
    RTC_CHECK((q * Vector3::UNIT_Y).y > 0.0f);
}

RTC_TEST(yaw_pitch_round_trip)
{
    Quaternion const q     = yawPitchToOrientation(0.7f, -0.3f);
    float            yaw   = 0.0f;
    float            pitch = 0.0f;
    forwardToYawPitch(q * Vector3::NEGATIVE_UNIT_Z, yaw, pitch);
    RTC_CHECK_NEAR(yaw, 0.7f, 1e-4);
    RTC_CHECK_NEAR(pitch, -0.3f, 1e-4);

    // A camera at sphericalOffset(az, ...) looking back at its focus has yaw == az.
    Vector3 const offset = sphericalOffset(1.1f, 0.4f, 5.0f);
    RTC_CHECK_NEAR(offset.length(), 5.0f, 1e-4);
    forwardToYawPitch(-offset, yaw, pitch);
    RTC_CHECK_NEAR(yaw, 1.1f, 1e-4);
    RTC_CHECK_NEAR(pitch, -0.4f, 1e-4);
    RTC_CHECK_VEC_NEAR(sphericalOffset(0.0f, 0.0f, 2.0f), Vector3(0, 0, 2), 1e-5f);
}

RTC_TEST(slerp_direction_stays_on_the_unit_sphere)
{
    Vector3 const mid = slerpDirection(Vector3::UNIT_X * 3.0f, Vector3::UNIT_Z, 0.5f);
    RTC_CHECK_VEC_NEAR(mid, Vector3(1, 0, 1).normalisedCopy(), 1e-4f);

    Vector3 const opposite = slerpDirection(Vector3::UNIT_X, Vector3::NEGATIVE_UNIT_X, 0.5f);
    RTC_CHECK_NEAR(opposite.length(), 1.0f, 1e-4);
    RTC_CHECK_NEAR(opposite.dotProduct(Vector3::UNIT_X), 0.0f, 1e-4);

    RTC_CHECK_VEC_NEAR(slerpDirection(Vector3::UNIT_Y, Vector3::UNIT_Z, 1.0f), Vector3::UNIT_Z, 1e-4f);
}

RTC_TEST(gradient_noise_is_smooth_bounded_and_seeded)
{
    float maximum     = 0.0f;
    float largestStep = 0.0f;
    float previous    = gradientNoise(0.0f, 7);
    for (int i = 1; i < 5000; ++i)
    {
        float const value = gradientNoise(static_cast<float>(i) * 0.01f, 7);
        maximum           = std::max(maximum, std::abs(value));
        largestStep       = std::max(largestStep, std::abs(value - previous));
        previous          = value;
    }
    RTC_CHECK(maximum <= 1.01f);
    RTC_CHECK(maximum > 0.3f);
    RTC_CHECK(largestStep < 0.05f);
    RTC_CHECK(gradientNoise(3.37f, 1) != gradientNoise(3.37f, 2));
    RTC_CHECK_NEAR(gradientNoise(5.0f, 3), 0.0f, 1e-6); // zero at lattice points
}

// -----------------------------------------------------------------------------------------
// Splines
// -----------------------------------------------------------------------------------------

RTC_TEST(spline_on_a_straight_line_is_arc_length_parameterised)
{
    CCatmullRomSpline const spline({Vector3(0, 0, 0), Vector3(10, 0, 0), Vector3(20, 0, 0)});
    RTC_CHECK(spline.isValid());
    RTC_CHECK(spline.getSegmentCount() == 2);
    RTC_CHECK_NEAR(spline.getLength(), 20.0f, 1e-3);
    RTC_CHECK_VEC_NEAR(spline.evaluate(1.0f), Vector3(10, 0, 0), 1e-4f);
    RTC_CHECK_VEC_NEAR(spline.evaluateAtDistance(5.0f), Vector3(5, 0, 0), 1e-2f);
    RTC_CHECK_VEC_NEAR(spline.evaluateAtDistance(100.0f), Vector3(20, 0, 0), 1e-4f);
    RTC_CHECK_NEAR(spline.closestDistance(Vector3(7, 3, 0)), 7.0f, 1e-2);
    RTC_CHECK_VEC_NEAR(spline.tangentAtDistance(12.0f), Vector3::UNIT_X, 1e-3f);
}

RTC_TEST(spline_passes_through_its_control_points)
{
    std::vector<Vector3> const points{
        Vector3(0, 0, 0), Vector3(4, 2, 1), Vector3(9, 0, -3), Vector3(9.5f, 0, -3.2f), Vector3(15, 5, 4),
    };
    CCatmullRomSpline const spline(points);
    for (std::size_t i = 0; i < points.size(); ++i)
    {
        RTC_CHECK_VEC_NEAR(spline.evaluate(static_cast<float>(i)), points[i], 1e-3f);
    }

    // Distance <-> parameter round trip.
    for (float const u : {0.3f, 1.0f, 2.6f, 3.9f})
    {
        RTC_CHECK_NEAR(spline.parameterAtDistance(spline.distanceAtParameter(u)), u, 2e-3);
    }

    // The closest point to a control point is that control point.
    float const distance = spline.closestDistance(points[2]);
    RTC_CHECK_VEC_NEAR(spline.evaluateAtDistance(distance), points[2], 0.02f);
}

RTC_TEST(closed_spline_wraps_around)
{
    CCatmullRomSpline const loop({Vector3(10, 0, 0), Vector3(0, 0, 10), Vector3(-10, 0, 0), Vector3(0, 0, -10)}, true);
    RTC_CHECK(loop.isClosed());
    RTC_CHECK(loop.getSegmentCount() == 4);
    RTC_CHECK_VEC_NEAR(loop.evaluate(4.0f), Vector3(10, 0, 0), 1e-3f);
    RTC_CHECK_VEC_NEAR(loop.evaluateAtDistance(loop.getLength() + 0.001f), Vector3(10, 0, 0), 0.05f);
    // The loop passes through every point, so it is longer than the square through them,
    // and with only four points it stays just inside the circle of radius 10.
    float const chordPerimeter = 4.0f * std::sqrt(200.0f);
    RTC_CHECK(loop.getLength() > chordPerimeter);
    RTC_CHECK(loop.getLength() < 2.0f * kPi * 10.0f);
}
