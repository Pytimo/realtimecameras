#include "viewport/cviewportmanager.h"

#include <algorithm>
#include <stdexcept>

namespace rtc {

//------------------------------------------------------------------------------------------
TViewportHandle CViewportManager::createViewport(SViewportInfo const& viewportInfo, TCameraId const cameraId,
                                                 bool const active)
{
    TViewportHandle const newHandle = mHandleCounter + 1;
    if (newHandle == kInvalidViewportHandle)
    {
        throw std::overflow_error("CViewportManager ran out of viewport handles");
    }
    mHandleCounter = newHandle;
    mViewportMap.emplace(newHandle, std::make_unique<CViewport>(newHandle, viewportInfo, cameraId, active));
    return newHandle;
}
//------------------------------------------------------------------------------------------
void CViewportManager::deleteViewport(TViewportHandle const handle)
{
    if (mViewportMap.contains(handle) &&
        std::find(mDeletionList.begin(), mDeletionList.end(), handle) == mDeletionList.end())
    {
        mDeletionList.push_back(handle);
    }
}
//------------------------------------------------------------------------------------------
void CViewportManager::clearDeletionList()
{
    for (TViewportHandle const handle : mDeletionList)
    {
        removeViewport(handle);
    }
    mDeletionList.clear();
}
//------------------------------------------------------------------------------------------
void CViewportManager::removeViewport(TViewportHandle const handle)
{
    mViewportMap.erase(handle);
}
//------------------------------------------------------------------------------------------
void CViewportManager::update(CCameraManager& cameraManager, CCameraShakeManager const* shakeManager,
                              float const deltaTime)
{
    for (auto& [handle, viewport] : mViewportMap)
    {
        if (viewport->isActive())
        {
            viewport->update(cameraManager, shakeManager, deltaTime);
        }
    }
}
//------------------------------------------------------------------------------------------
void CViewportManager::setActive(TViewportHandle const handle, bool const active)
{
    if (CViewport* const viewport = getViewport(handle))
    {
        viewport->setActive(active);
    }
}
//------------------------------------------------------------------------------------------
void CViewportManager::setCamera(TViewportHandle const handle, TCameraId const cameraId, STransition const& transition)
{
    if (CViewport* const viewport = getViewport(handle))
    {
        viewport->setCamera(cameraId, transition);
    }
}
//------------------------------------------------------------------------------------------
CViewport* CViewportManager::getViewport(TViewportHandle const handle)
{
    auto const iter = mViewportMap.find(handle);
    return iter != mViewportMap.end() ? iter->second.get() : nullptr;
}
//------------------------------------------------------------------------------------------
CViewport const* CViewportManager::getViewport(TViewportHandle const handle) const
{
    auto const iter = mViewportMap.find(handle);
    return iter != mViewportMap.end() ? iter->second.get() : nullptr;
}

} // namespace rtc
