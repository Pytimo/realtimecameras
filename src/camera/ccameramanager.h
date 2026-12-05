#pragma once

#include "camera/ccamerashakemanager.h"
#include "camera/cgamecamera.h"
#include "types/rtc_types.h"

#include <concepts>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace rtc {

class CControlManager;
class IDebugDraw;

/// Owns every camera behaviour and updates them each frame.
///
/// Cameras are identified by TCameraId handles; viewports refer to cameras by id so a camera
/// can be removed without leaving dangling pointers behind.
class CCameraManager
{
public:
    CCameraManager();
    ~CCameraManager();

    CCameraManager(CCameraManager const&)            = delete;
    CCameraManager& operator=(CCameraManager const&) = delete;

    /// Creates a camera of type T. Extra arguments are forwarded after (id, name).
    template <std::derived_from<CGameCamera> T, typename... TArgs>
    T& createCamera(std::string name, TArgs&&... args)
    {
        TCameraId const id        = nextCameraId();
        auto            camera    = std::make_unique<T>(id, std::move(name), std::forward<TArgs>(args)...);
        T&              reference = *camera;
        mCameraMap.emplace(id, std::move(camera));
        return reference;
    }

    /// Creates a default-configured camera of the given type and returns its id.
    TCameraId createCamera(std::string name, ECameraType cameraType, bool active = true);

    void removeCamera(TCameraId cameraId);
    void removeAllCameras();

    [[nodiscard]] CGameCamera*       getCamera(TCameraId cameraId);
    [[nodiscard]] CGameCamera const* getCamera(TCameraId cameraId) const;
    [[nodiscard]] CGameCamera*       findCamera(std::string_view name);

    /// The camera with @p cameraId if it is a T, otherwise nullptr.
    template <std::derived_from<CGameCamera> T>
    [[nodiscard]] T* getCameraAs(TCameraId const cameraId)
    {
        CGameCamera* camera = getCamera(cameraId);
        return camera && camera->getType() == T::kType ? static_cast<T*>(camera) : nullptr;
    }

    [[nodiscard]] std::map<TCameraId, std::unique_ptr<CGameCamera>> const& getCameras() const { return mCameraMap; }

    /// Runs one frame: preThink, think (every active camera), postThink (shake).
    void update(CControlManager const& controlManager, float deltaTime);

    void drawDebug(IDebugDraw& draw) const;

    [[nodiscard]] CCameraShakeManager&       getShakeManager() { return mShakeManager; }
    [[nodiscard]] CCameraShakeManager const& getShakeManager() const { return mShakeManager; }

private:
    [[nodiscard]] TCameraId nextCameraId();

    void preThink(float deltaTime);
    void think(CControlManager const& controlManager, float deltaTime);
    void postThink(float deltaTime);

    std::map<TCameraId, std::unique_ptr<CGameCamera>> mCameraMap;
    TCameraId                                         mIdCounter = kInvalidCameraId;
    CCameraShakeManager                               mShakeManager;
};

} // namespace rtc
