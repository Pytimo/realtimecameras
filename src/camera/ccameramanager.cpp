#include "camera/ccameramanager.h"

#include "camera/cfirstpersoncamera.h"
#include "camera/corbitcamera.h"
#include "camera/csplinecamera.h"
#include "camera/cstationarycamera.h"
#include "camera/cthirdpersoncamera.h"
#include "input/ccontrolmanager.h"

#include <stdexcept>

namespace rtc {

//------------------------------------------------------------------------------------------
CCameraManager::CCameraManager() = default;
//------------------------------------------------------------------------------------------
CCameraManager::~CCameraManager() = default;
//------------------------------------------------------------------------------------------
TCameraId CCameraManager::nextCameraId()
{
    TCameraId const newId = mIdCounter + 1;
    if (newId == kInvalidCameraId)
    {
        throw std::overflow_error("CCameraManager ran out of camera ids");
    }
    mIdCounter = newId;
    return newId;
}
//------------------------------------------------------------------------------------------
TCameraId CCameraManager::createCamera(std::string name, ECameraType const cameraType, bool const active)
{
    CGameCamera* camera = nullptr;
    switch (cameraType)
    {
        case ECameraType::FirstPerson: camera = &createCamera<CFirstPersonCamera>(std::move(name)); break;
        case ECameraType::ThirdPerson: camera = &createCamera<CThirdPersonCamera>(std::move(name)); break;
        case ECameraType::Orbit:       camera = &createCamera<COrbitCamera>(std::move(name)); break;
        case ECameraType::Spline:      camera = &createCamera<CSplineCamera>(std::move(name)); break;
        case ECameraType::Stationary:  camera = &createCamera<CStationaryCamera>(std::move(name)); break;
    }
    if (!camera)
    {
        return kInvalidCameraId;
    }
    camera->setActive(active);
    return camera->getCameraId();
}
//------------------------------------------------------------------------------------------
void CCameraManager::removeCamera(TCameraId const cameraId)
{
    mCameraMap.erase(cameraId);
}
//------------------------------------------------------------------------------------------
void CCameraManager::removeAllCameras()
{
    mCameraMap.clear();
}
//------------------------------------------------------------------------------------------
CGameCamera* CCameraManager::getCamera(TCameraId const cameraId)
{
    auto const iter = mCameraMap.find(cameraId);
    return iter != mCameraMap.end() ? iter->second.get() : nullptr;
}
//------------------------------------------------------------------------------------------
CGameCamera const* CCameraManager::getCamera(TCameraId const cameraId) const
{
    auto const iter = mCameraMap.find(cameraId);
    return iter != mCameraMap.end() ? iter->second.get() : nullptr;
}
//------------------------------------------------------------------------------------------
CGameCamera* CCameraManager::findCamera(std::string_view const name)
{
    for (auto& [id, camera] : mCameraMap)
    {
        if (camera->getName() == name)
        {
            return camera.get();
        }
    }
    return nullptr;
}
//------------------------------------------------------------------------------------------
void CCameraManager::update(CControlManager const& controlManager, float const deltaTime)
{
    preThink(deltaTime);
    think(controlManager, deltaTime);
    postThink(deltaTime);
}
//------------------------------------------------------------------------------------------
void CCameraManager::preThink(float /*deltaTime*/)
{
    // Reserved for work that must happen before any camera runs (adding or removing cameras
    // queued during the previous frame, global constraints, ...).
}
//------------------------------------------------------------------------------------------
void CCameraManager::think(CControlManager const& controlManager, float const deltaTime)
{
    for (auto& [id, camera] : mCameraMap)
    {
        if (camera->isActive())
        {
            camera->update(controlManager.getControllerDataOrIdle(camera->getControllerId()), deltaTime);
        }
    }
}
//------------------------------------------------------------------------------------------
void CCameraManager::postThink(float const deltaTime)
{
    mShakeManager.update(deltaTime);
}
//------------------------------------------------------------------------------------------
void CCameraManager::drawDebug(IDebugDraw& draw) const
{
    for (auto const& [id, camera] : mCameraMap)
    {
        if (camera->isActive())
        {
            camera->drawDebug(draw);
        }
    }
}

} // namespace rtc
