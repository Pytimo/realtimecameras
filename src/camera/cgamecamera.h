#pragma once

#include "camera/scamerastate.h"
#include "input/ccontrolmanager.h"
#include "types/rtc_types.h"

#include <span>
#include <string>

namespace rtc {

class IDebugDraw;
struct SControllerData;

enum class ECameraType
{
    FirstPerson,
    ThirdPerson,
    Orbit,
    Spline,
    Stationary,
};

char const*                  toString(ECameraType type);
std::span<ECameraType const> allCameraTypes();

/// Base class for camera behaviours.
///
/// A behaviour does not own a render camera. Each frame it turns its inputs (controller,
/// subject, world) into an SCameraState. Viewports decide which camera they present and
/// blend between cameras during transitions. CRenderManager applies the final result to
/// the engine. This split is what makes transitions, camera shake and split-screen composable.
class CGameCamera
{
public:
    virtual ~CGameCamera();

    CGameCamera(CGameCamera const&)            = delete;
    CGameCamera& operator=(CGameCamera const&) = delete;

    /// Advances the behaviour by @p deltaTime seconds.
    virtual void update(SControllerData const& input, float deltaTime) = 0;

    /// Called when a viewport switches to this camera. @p previous is what the viewport was
    /// showing, so a behaviour can start from a matching pose instead of popping.
    virtual void onActivate(SCameraState const& previous);

    /// Draws the behaviour's internals (targets, rays, paths).
    virtual void drawDebug(IDebugDraw& draw) const;

    [[nodiscard]] ECameraType        getType() const { return mType; }
    [[nodiscard]] TCameraId          getCameraId() const { return mCameraId; }
    [[nodiscard]] std::string const& getName() const { return mName; }

    /// Inactive cameras are not updated.
    void               setActive(bool const active) { mActive = active; }
    [[nodiscard]] bool isActive() const { return mActive; }

    /// Which controller drives this camera; kControllerId_None means it ignores input.
    void              setControllerId(int const controllerId) { mControllerId = controllerId; }
    [[nodiscard]] int getControllerId() const { return mControllerId; }

    [[nodiscard]] SCameraState const& getState() const { return mState; }

    void                setFov(Angle const fovY) { mState.fovY = fovY; }
    [[nodiscard]] Angle getFov() const { return mState.fovY; }

protected:
    CGameCamera(TCameraId cameraId, std::string name, ECameraType type);

    SCameraState mState;

private:
    TCameraId   mCameraId;
    std::string mName;
    ECameraType mType;
    bool        mActive       = true;
    int         mControllerId = CControlManager::kControllerId_None;
};

} // namespace rtc
