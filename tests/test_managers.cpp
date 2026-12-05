#include "rtc_test.h"

#include <algorithm>
#include <string>

#include "camera/ccamerahintmanager.h"
#include "camera/ccameramanager.h"
#include "camera/ccamerashakemanager.h"
#include "camera/cfirstpersoncamera.h"
#include "camera/corbitcamera.h"
#include "camera/cstationarycamera.h"
#include "collision/ccollisionworld.h"
#include "input/ccontrolmanager.h"
#include "viewport/cviewportmanager.h"

using namespace rtc;

namespace {

constexpr float kDt = 1.0f / 60.0f;

/// A camera manager with two fixed cameras looking at the origin from +X and -X.
struct SFixture
{
    SFixture()
    {
        auto& a = cameras.createCamera<CStationaryCamera>("A");
        a.setPosition(Vector3(10, 0, 0));
        a.setLookAtPoint(Vector3::ZERO);
        a.setOrientationDamping(0.0f);
        cameraA = a.getCameraId();

        auto& b = cameras.createCamera<CStationaryCamera>("B");
        b.setPosition(Vector3(0, 0, 10));
        b.setLookAtPoint(Vector3::ZERO);
        b.setOrientationDamping(0.0f);
        cameraB = b.getCameraId();

        auto& c = cameras.createCamera<CStationaryCamera>("C");
        c.setPosition(Vector3(0, 10, 0.1f));
        c.setLookAtPoint(Vector3::ZERO);
        c.setOrientationDamping(0.0f);
        cameraC = c.getCameraId();
    }

    void step(CViewport& viewport, float const seconds = kDt)
    {
        cameras.update(controls, seconds);
        viewport.update(cameras, &cameras.getShakeManager(), seconds);
    }

    CControlManager controls;
    CCameraManager  cameras;
    TCameraId       cameraA = kInvalidCameraId;
    TCameraId       cameraB = kInvalidCameraId;
    TCameraId       cameraC = kInvalidCameraId;
};

} // namespace

// -----------------------------------------------------------------------------------------
// Camera manager
// -----------------------------------------------------------------------------------------

RTC_TEST(camera_manager_hands_out_unique_ids_and_typed_access)
{
    CCameraManager cameras;
    TCameraId      ids[5]{};
    std::size_t    i = 0;
    for (ECameraType const type : allCameraTypes())
    {
        ids[i] = cameras.createCamera(std::string("camera") + std::to_string(i), type);
        RTC_CHECK(ids[i] != kInvalidCameraId);
        RTC_CHECK(cameras.getCamera(ids[i])->getType() == type);
        ++i;
    }
    for (std::size_t a = 0; a < 5; ++a)
    {
        for (std::size_t b = a + 1; b < 5; ++b)
        {
            RTC_CHECK(ids[a] != ids[b]);
        }
    }

    RTC_CHECK(cameras.getCameraAs<CFirstPersonCamera>(ids[0]) != nullptr);
    RTC_CHECK(cameras.getCameraAs<COrbitCamera>(ids[0]) == nullptr);
    RTC_CHECK(cameras.findCamera("camera2") == cameras.getCamera(ids[2]));

    cameras.removeCamera(ids[1]);
    RTC_CHECK(cameras.getCamera(ids[1]) == nullptr);
    RTC_CHECK(cameras.getCameras().size() == 4);
}

RTC_TEST(camera_manager_routes_controller_input_to_the_right_camera)
{
    CControlManager controls;
    CCameraManager  cameras;
    auto&           driven = cameras.createCamera<CFirstPersonCamera>("driven");
    auto&           idle   = cameras.createCamera<CFirstPersonCamera>("idle");
    driven.setControllerId(CControlManager::kControllerId_0);

    controls.getControllerData(CControlManager::kControllerId_0).pointerX.relative = 50;
    cameras.update(controls, kDt);

    RTC_CHECK(driven.getYaw().valueDegrees() < -1.0f);
    RTC_CHECK_NEAR(idle.getYaw().valueDegrees(), 0.0f, 1e-6);

    idle.setActive(false);
    controls.getControllerData(CControlManager::kControllerId_0).pointerX.relative = 0;
    controls.getControllerData(CControlManager::kControllerId_0).moveStick.y       = 1.0f;
    idle.setControllerId(CControlManager::kControllerId_0);
    Vector3 const before = idle.getPosition();
    cameras.update(controls, kDt);
    RTC_CHECK_VEC_NEAR(idle.getPosition(), before, 1e-6f); // inactive cameras don't update
}

// -----------------------------------------------------------------------------------------
// Viewports and transitions
// -----------------------------------------------------------------------------------------

RTC_TEST(viewport_cut_is_immediate)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, Vector3(10, 0, 0), 1e-4f);

    viewport.setCameraId(f.cameraB);
    RTC_CHECK(!viewport.isTransitioning());
    f.step(viewport);
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, Vector3(0, 0, 10), 1e-4f);
    RTC_CHECK(viewport.getPreviousCameraId() == f.cameraA);
}

RTC_TEST(viewport_blends_between_cameras_over_the_transition)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);

    viewport.setCamera(f.cameraB, STransition::blend(1.0f, math::EEasing::Linear, EInterpolation::Linear));
    RTC_CHECK(viewport.isTransitioning());
    f.step(viewport, 0.5f);
    RTC_CHECK_NEAR(viewport.getTransitionProgress(), 0.5f, 1e-5);
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, Vector3(5, 0, 5), 1e-3f);

    f.step(viewport, 0.6f);
    RTC_CHECK(!viewport.isTransitioning());
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, Vector3(0, 0, 10), 1e-4f);
}

RTC_TEST(viewport_orbit_transition_keeps_distance_from_the_subject)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);

    viewport.setCamera(f.cameraB, STransition::blend(1.0f, math::EEasing::Linear, EInterpolation::FocusOrbit));
    for (int i = 0; i < 59; ++i)
    {
        f.step(viewport);
        RTC_CHECK_NEAR(viewport.getFinalState().position.length(), 10.0f, 1e-2);
    }
}

RTC_TEST(retargeting_mid_transition_starts_from_the_current_view)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);
    viewport.setCamera(f.cameraB, STransition::blend(1.0f));
    f.step(viewport, 0.5f);
    Vector3 const midway = viewport.getFinalState().position;

    viewport.setCamera(f.cameraC, STransition::blend(1.0f));
    f.step(viewport, 1e-4f);
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, midway, 1e-2f); // no pop
    RTC_CHECK(viewport.getPreviousCameraId() == f.cameraB);
}

RTC_TEST(viewport_applies_shake_on_top_unless_opted_out)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.cameras.getShakeManager().setTrauma(1.0f);
    f.step(viewport, 0.37f);
    RTC_CHECK(viewport.getFinalState().position.distance(viewport.getUnshakenState().position) > 1e-4f);

    viewport.setShakeScale(0.0f);
    f.step(viewport);
    RTC_CHECK_VEC_NEAR(viewport.getFinalState().position, viewport.getUnshakenState().position, 1e-6f);
}

RTC_TEST(viewport_manager_defers_deletion)
{
    CViewportManager      viewports;
    TViewportHandle const first  = viewports.createViewport(SViewportInfo(0, 0, 0.5f, 1), kInvalidCameraId, true);
    TViewportHandle const second = viewports.createViewport(SViewportInfo(0.5f, 0, 0.5f, 1), kInvalidCameraId, true);
    RTC_CHECK(first != kInvalidViewportHandle && second != kInvalidViewportHandle && first != second);

    viewports.deleteViewport(first);
    viewports.deleteViewport(first); // queued once
    RTC_CHECK(viewports.getDeletionList().size() == 1);
    RTC_CHECK(viewports.getViewport(first) != nullptr);

    viewports.clearDeletionList();
    RTC_CHECK(viewports.getViewport(first) == nullptr);
    RTC_CHECK(viewports.getViewport(second) != nullptr);
}

RTC_TEST(viewport_reports_layout_changes_once)
{
    CViewport viewport(3, SViewportInfo(), kInvalidCameraId, true);
    RTC_CHECK(viewport.checkUpdate()); // new viewports need an initial sync
    RTC_CHECK(!viewport.checkUpdate());
    viewport.setViewportInfo(SViewportInfo(0, 0, 0.5f, 0.5f));
    RTC_CHECK(viewport.checkUpdate());
    viewport.setViewportInfo(SViewportInfo(0, 0, 0.5f, 0.5f));
    RTC_CHECK(!viewport.checkUpdate());
    RTC_CHECK(viewport.getZOrder() == 3);
}

// -----------------------------------------------------------------------------------------
// Camera hints
// -----------------------------------------------------------------------------------------

RTC_TEST(camera_hints_pick_by_priority_and_fall_back_to_the_default)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);

    CCameraHintManager hints;
    hints.setDefaultCamera(f.cameraA, STransition::blend(0.5f));
    hints.setStickyMargin(0.75f);
    hints.addHint(CCameraHint("room", AxisAlignedBox(Vector3(0, -5, 0), Vector3(20, 5, 20)), f.cameraB, 0,
                              STransition::blend(1.0f), STransition::cut()));
    hints.addHint(CCameraHint("spot", Sphere(Vector3(10, 0, 10), 2.0f), f.cameraC, 5));

    RTC_CHECK(!hints.update(Vector3(-10, 0, -10), viewport));
    RTC_CHECK(hints.getActiveHint() == nullptr);

    RTC_CHECK(hints.update(Vector3(5, 0, 5), viewport));
    RTC_CHECK(hints.getActiveHint()->getName() == "room");
    RTC_CHECK(viewport.getCameraId() == f.cameraB);
    RTC_CHECK_NEAR(viewport.getTransition().duration, 1.0f, 1e-6);

    // Overlapping, higher priority.
    RTC_CHECK(hints.update(Vector3(10.5f, 0, 10), viewport));
    RTC_CHECK(hints.getActiveHint()->getName() == "spot");
    RTC_CHECK(viewport.getCameraId() == f.cameraC);

    // Back into the enclosing room.
    RTC_CHECK(hints.update(Vector3(15, 0, 15), viewport));
    RTC_CHECK(viewport.getCameraId() == f.cameraB);

    // Hysteresis: just outside the room is still the room...
    RTC_CHECK(!hints.update(Vector3(20.5f, 0, 10), viewport));
    RTC_CHECK(hints.getActiveHint() != nullptr);
    // ...until the subject is clearly outside. The room's exit transition (a cut) applies.
    RTC_CHECK(hints.update(Vector3(21.0f, 0, 10), viewport));
    RTC_CHECK(hints.getActiveHint() == nullptr);
    RTC_CHECK(viewport.getCameraId() == f.cameraA);
    RTC_CHECK(!viewport.isTransitioning());
}

RTC_TEST(camera_hints_respect_disabling_and_overrides)
{
    SFixture  f;
    CViewport viewport(1, SViewportInfo(), f.cameraA, true);
    f.step(viewport);

    CCameraHintManager hints;
    hints.setDefaultCamera(f.cameraA);
    auto& room = hints.addHint(CCameraHint("room", AxisAlignedBox(Vector3(0, -5, 0), Vector3(20, 5, 20)), f.cameraB));

    room.setEnabled(false);
    RTC_CHECK(!hints.update(Vector3(5, 0, 5), viewport));
    room.setEnabled(true);

    hints.setTransitionOverride(STransition::blend(2.5f));
    RTC_CHECK(hints.update(Vector3(5, 0, 5), viewport));
    RTC_CHECK_NEAR(viewport.getTransition().duration, 2.5f, 1e-6);

    // Manual control: the hint manager leaves the viewport alone...
    hints.setEnabled(false);
    viewport.setCameraId(f.cameraC);
    RTC_CHECK(!hints.update(Vector3(5, 0, 5), viewport));
    RTC_CHECK(viewport.getCameraId() == f.cameraC);
    // ...and takes it back when re-enabled.
    hints.setEnabled(true);
    RTC_CHECK(hints.update(Vector3(5, 0, 5), viewport));
    RTC_CHECK(viewport.getCameraId() == f.cameraB);

    RTC_CHECK(hints.removeHint("room"));
    RTC_CHECK(hints.getActiveHint() == nullptr);
}

// -----------------------------------------------------------------------------------------
// Shake, input and collision
// -----------------------------------------------------------------------------------------

RTC_TEST(shake_decays_and_is_deterministic)
{
    SCameraState const state = SCameraState::lookAt(Vector3(0, 2, 10), Vector3::ZERO);

    CCameraShakeManager calm;
    SCameraState const  untouched = calm.apply(state);
    RTC_CHECK_VEC_NEAR(untouched.position, state.position, 1e-6f);

    CCameraShakeManager a;
    CCameraShakeManager b;
    a.addTrauma(0.6f);
    a.addTrauma(0.6f);
    RTC_CHECK_NEAR(a.getTrauma(), 1.0f, 1e-6); // clamped
    b.setTrauma(1.0f);
    a.update(0.25f);
    b.update(0.25f);
    RTC_CHECK_NEAR(a.getShakeAmount(), 0.75f * 0.75f, 1e-5);
    RTC_CHECK_VEC_NEAR(a.apply(state).position, b.apply(state).position, 1e-6f);
    RTC_CHECK(a.apply(state).forward().distance(state.forward()) > 1e-5f);

    a.update(2.0f);
    RTC_CHECK_NEAR(a.getTrauma(), 0.0f, 1e-6);
    RTC_CHECK_VEC_NEAR(a.apply(state).position, state.position, 1e-6f);
}

RTC_TEST(controller_button_edges)
{
    RTC_CHECK(BUTTONS_DOWN(0b0011u, 0b0110u) == 0b0100u);
    RTC_CHECK(BUTTONS_UP(0b0011u, 0b0110u) == 0b0001u);

    CControlManager controls;
    RTC_CHECK(controls.getControllerDataOrIdle(CControlManager::kControllerId_None).buttons == 0);
    controls.getControllerData(1).buttons = kButton_Jump;
    RTC_CHECK(controls.getControllerDataOrIdle(1).isHeld(kButton_Jump));
}

RTC_TEST(collision_world_sphere_casts_and_resolves)
{
    CAabbCollisionWorld world;
    world.addBox(AxisAlignedBox(Vector3(4, -1, -1), Vector3(6, 1, 1)));

    auto const hit = world.sphereCast(Vector3::ZERO, Vector3::UNIT_X, 10.0f, 0.5f);
    RTC_CHECK(hit.has_value());
    if (hit)
    {
        RTC_CHECK_NEAR(hit->distance, 3.5f, 1e-4);
        RTC_CHECK_VEC_NEAR(hit->normal, Vector3::NEGATIVE_UNIT_X, 1e-6f);
    }
    RTC_CHECK(!world.sphereCast(Vector3::ZERO, Vector3::UNIT_X, 3.0f, 0.5f).has_value());
    RTC_CHECK(!world.sphereCast(Vector3::ZERO, Vector3::UNIT_Z, 10.0f, 0.5f).has_value());
    RTC_CHECK(!world.sphereCast(Vector3(5, 0, 0), Vector3::UNIT_X, 10.0f, 0.1f).has_value());

    Vector3 const pushed = world.resolveCylinder(Vector3(3.8f, -1, 0), 0.5f, 2.0f);
    RTC_CHECK_NEAR(pushed.x, 3.5f, 1e-4);
    Vector3 const above = world.resolveCylinder(Vector3(5, 1.5f, 0), 0.5f, 2.0f);
    RTC_CHECK_VEC_NEAR(above, Vector3(5, 1.5f, 0), 1e-6f);
}
