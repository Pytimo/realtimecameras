#include "rtc_test.h"

#include <algorithm>
#include <string>

#include "camera/cfirstpersoncamera.h"
#include "camera/corbitcamera.h"
#include "camera/csplinecamera.h"
#include "camera/cstationarycamera.h"
#include "camera/cthirdpersoncamera.h"
#include "collision/ccollisionworld.h"
#include "game/cactor.h"
#include "input/scontrollerdata.h"

using namespace rtc;

namespace {

constexpr float kDt = 1.0f / 60.0f;

template <typename TCamera>
void run(TCamera& camera, float const seconds, SControllerData const& input = {})
{
    int const steps = static_cast<int>(seconds / kDt + 0.5f);
    for (int i = 0; i < steps; ++i)
    {
        camera.update(input, kDt);
    }
}

float horizontalDistance(Vector3 const& a, Vector3 const& b)
{
    Vector3 d = a - b;
    d.y       = 0.0f;
    return d.length();
}

} // namespace

// -----------------------------------------------------------------------------------------
// Camera state blending
// -----------------------------------------------------------------------------------------

RTC_TEST(blend_hits_both_end_points)
{
    SCameraState const from = SCameraState::lookAt(Vector3(10, 2, 0), Vector3::ZERO, Angle::degrees(40));
    SCameraState const to   = SCameraState::lookAt(Vector3(0, 5, -8), Vector3(1, 0, 0), Angle::degrees(70));
    for (EInterpolation const interpolation : allInterpolations())
    {
        SCameraState const start = blendCameraStates(from, to, 0.0f, interpolation);
        SCameraState const end   = blendCameraStates(from, to, 1.0f, interpolation);
        RTC_CHECK_VEC_NEAR(start.position, from.position, 1e-4f);
        RTC_CHECK_VEC_NEAR(end.position, to.position, 1e-3f);
        RTC_CHECK_VEC_NEAR(end.forward(), to.forward(), 1e-3f);
        RTC_CHECK_NEAR(end.fovY.valueDegrees(), 70.0f, 1e-3);
    }
}

RTC_TEST(focus_orbit_blend_goes_around_the_subject_not_through_it)
{
    // Two cameras on opposite sides of the same subject.
    SCameraState const from = SCameraState::lookAt(Vector3(10, 0, 0), Vector3::ZERO);
    SCameraState const to   = SCameraState::lookAt(Vector3(-10, 0, 0), Vector3::ZERO);

    SCameraState const linear = blendCameraStates(from, to, 0.5f, EInterpolation::Linear);
    SCameraState const orbit  = blendCameraStates(from, to, 0.5f, EInterpolation::FocusOrbit);

    RTC_CHECK_NEAR(linear.position.length(), 0.0f, 1e-3); // straight through the subject
    RTC_CHECK_NEAR(orbit.position.length(), 10.0f, 1e-3); // stays at a sensible distance
    // ...and keeps looking at the subject.
    RTC_CHECK_VEC_NEAR(orbit.forward(), (-orbit.position).normalisedCopy(), 1e-3f);
}

RTC_TEST(focus_orbit_blend_without_focus_points_falls_back_to_linear)
{
    SCameraState from;
    from.position = Vector3(0, 0, 0);
    SCameraState to;
    to.position            = Vector3(10, 0, 0);
    SCameraState const mid = blendCameraStates(from, to, 0.5f, EInterpolation::FocusOrbit);
    RTC_CHECK_VEC_NEAR(mid.position, Vector3(5, 0, 0), 1e-4f);
}

// -----------------------------------------------------------------------------------------
// First person
// -----------------------------------------------------------------------------------------

RTC_TEST(first_person_turns_with_the_mouse_and_clamps_pitch)
{
    CFirstPersonCamera camera(1, "fps");
    camera.setPosition(Vector3(0, 0, 10));
    camera.lookAt(Vector3::ZERO);
    RTC_CHECK_VEC_NEAR(camera.getState().forward(), Vector3(0, 0, -1), 1e-4f);

    SControllerData input;
    input.pointerX.relative = 100; // mouse right -> turn right (towards +X)
    camera.update(input, kDt);
    RTC_CHECK(camera.getState().forward().x > 0.2f);
    RTC_CHECK_NEAR(camera.getYaw().valueDegrees(), -15.0f, 1e-3);

    input                   = {};
    input.pointerY.relative = -100000; // a huge look up
    camera.update(input, kDt);
    RTC_CHECK_NEAR(camera.getPitch().valueDegrees(), 89.0f, 1e-3);
}

RTC_TEST(first_person_moves_along_its_view)
{
    CFirstPersonCamera camera(1, "fps");
    camera.setPosition(Vector3::ZERO);
    camera.lookAt(Vector3(1, 0, 0));
    camera.setMoveSpeed(10.0f);

    SControllerData input;
    input.moveStick.y = 1.0f;
    run(camera, 2.0f, input);
    RTC_CHECK(camera.getPosition().x > 17.0f && camera.getPosition().x < 20.5f);
    RTC_CHECK_NEAR(camera.getPosition().z, 0.0f, 1e-3);
}

// -----------------------------------------------------------------------------------------
// Third person
// -----------------------------------------------------------------------------------------

RTC_TEST(third_person_starts_behind_the_subject)
{
    CActor             player("player"); // faces +Z
    CThirdPersonCamera camera(1, "chase");
    camera.setTarget(&player);
    camera.update({}, kDt);

    auto const&   settings = camera.settings();
    Vector3 const pivot    = player.getPosition() + Vector3(0, settings.pivotHeight, 0);
    RTC_CHECK(camera.getState().position.z < -4.0f); // behind (the subject faces +Z)
    RTC_CHECK_NEAR(camera.getState().position.distance(pivot), settings.distance, 0.05);
    RTC_CHECK(camera.getState().forward().z > 0.8f); // looking forward over the subject
    RTC_CHECK(camera.getState().focusPoint.has_value());
}

RTC_TEST(third_person_pulls_in_front_of_occluders_and_eases_back)
{
    CActor              player("player");
    CAabbCollisionWorld world;
    // A wall between the subject (at the origin, facing +Z) and the camera behind it.
    world.addBox(AxisAlignedBox(Vector3(-5, 0, -3.2f), Vector3(5, 5, -2.8f)));

    CThirdPersonCamera camera(1, "chase");
    camera.setTarget(&player);
    camera.setCollisionWorld(&world);
    run(camera, 0.5f);

    RTC_CHECK(camera.isObstructed());
    RTC_CHECK(camera.getState().position.z > -2.8f + camera.settings().collisionRadius * 0.5f);

    // Remove the wall: the camera eases back out to its preferred distance, not instantly.
    CAabbCollisionWorld emptyWorld;
    camera.setCollisionWorld(&emptyWorld);
    camera.update({}, kDt);
    float const afterOneFrame = camera.getState().position.z;
    RTC_CHECK(afterOneFrame > -4.0f);
    run(camera, 2.0f);
    RTC_CHECK(!camera.isObstructed());
    RTC_CHECK(camera.getState().position.z < -5.0f);
}

RTC_TEST(third_person_swings_behind_a_moving_subject)
{
    CActor             player("player");
    CThirdPersonCamera camera(1, "chase");
    camera.setTarget(&player);
    camera.update({}, kDt);

    // Run along +X for a while with no look input.
    player.setVelocity(Vector3(5, 0, 0));
    for (int i = 0; i < 6 * 60; ++i)
    {
        player.setPosition(player.getPosition() + player.getVelocity() * kDt);
        camera.update({}, kDt);
    }
    Vector3 const toCamera = camera.getState().position - player.getPosition();
    RTC_CHECK(toCamera.x < -3.0f); // now trailing behind along -X
    RTC_CHECK(std::abs(toCamera.z) < 1.5f);
}

RTC_TEST(third_person_fixed_azimuth_ignores_horizontal_look)
{
    CActor             player("player");
    CThirdPersonCamera camera(1, "overhead");
    camera.settings().fixedAzimuth = Angle::degrees(90.0f);
    camera.setTarget(&player);

    SControllerData input;
    input.pointerX.relative = 500;
    run(camera, 2.0f, input);
    RTC_CHECK_NEAR(camera.getAzimuth().valueDegrees(), 90.0f, 0.5);
    RTC_CHECK(camera.getState().position.x > 3.0f); // azimuth 90 degrees puts it on +X
}

// -----------------------------------------------------------------------------------------
// Orbit, spline and stationary
// -----------------------------------------------------------------------------------------

RTC_TEST(orbit_camera_orbits_its_focus)
{
    COrbitCamera camera(1, "orbit");
    camera.setFocusPoint(Vector3(1, 2, 3));
    camera.setOrbit(Angle::radians(0.0f), Angle::radians(0.0f), 10.0f);
    RTC_CHECK_VEC_NEAR(camera.getState().position, Vector3(1, 2, 13), 1e-4f);

    camera.settings().autoRotateSpeed = Angle::degrees(90.0f);
    camera.settings().userControl     = false;
    run(camera, 1.0f);
    RTC_CHECK_NEAR(camera.getState().position.distance(Vector3(1, 2, 3)), 10.0f, 1e-2);
    RTC_CHECK(camera.getState().position.x > 5.0f); // swung most of the way to +X
}

RTC_TEST(spline_camera_tracks_its_target_along_the_rail)
{
    CActor player("player");
    player.setPosition(Vector3(25, 0, 0));

    CSplineCamera camera(1, "rail");
    camera.setPath(CCatmullRomSpline({Vector3(0, 5, 10), Vector3(20, 5, 10), Vector3(40, 5, 10)}));
    camera.setTarget(&player);
    camera.onActivate({});
    RTC_CHECK_NEAR(camera.getState().position.x, 25.0f, 0.05);

    player.setPosition(Vector3(10, 0, 0));
    run(camera, 3.0f);
    RTC_CHECK_NEAR(camera.getState().position.x, 10.0f, 0.05);
    RTC_CHECK_VEC_NEAR(camera.getState().forward(), (Vector3(10, 1.5f, 0) - Vector3(10, 5, 10)).normalisedCopy(),
                       0.02f);
}

RTC_TEST(timed_spline_camera_follows_its_schedule)
{
    CSplineCamera camera(1, "flythrough");
    camera.setPath(CCatmullRomSpline({Vector3(0, 0, 0), Vector3(20, 0, 0), Vector3(40, 0, 0)}));
    camera.setMode(CSplineCamera::EMode::Timed);
    camera.setLookMode(CSplineCamera::ELookMode::Tangent);
    camera.setEasing(math::EEasing::Linear);
    camera.setDuration(2.0f);

    run(camera, 1.0f);
    RTC_CHECK_NEAR(camera.getDistanceAlongPath(), 20.0f, 0.5);
    RTC_CHECK(!camera.isFinished());
    RTC_CHECK_VEC_NEAR(camera.getState().forward(), Vector3::UNIT_X, 0.05f);
    RTC_CHECK(!camera.getState().focusPoint.has_value());

    run(camera, 1.5f);
    RTC_CHECK(camera.isFinished());
    RTC_CHECK_VEC_NEAR(camera.getState().position, Vector3(40, 0, 0), 1e-3f);

    camera.restart();
    RTC_CHECK(!camera.isFinished());
}

RTC_TEST(stationary_camera_zooms_to_keep_its_subject_framed)
{
    CActor            player("player");
    CStationaryCamera camera(1, "security");
    camera.setPosition(Vector3(0, 5, 0));
    camera.setTarget(&player);
    camera.setAutoZoom(true);

    player.setPosition(Vector3(0, 0, 8));
    camera.onActivate({});
    float const nearFov = camera.getFov().valueDegrees();

    player.setPosition(Vector3(0, 0, 30));
    run(camera, 3.0f);
    float const farFov = camera.getFov().valueDegrees();

    RTC_CHECK(farFov < nearFov);
    Vector3 const toSubject = (player.getPosition() + Vector3(0, 1.2f, 0)) - camera.getState().position;
    RTC_CHECK_VEC_NEAR(camera.getState().forward(), toSubject.normalisedCopy(), 0.01f);
    RTC_CHECK(horizontalDistance(camera.getState().position, Vector3(0, 5, 0)) < 1e-6f);
}
