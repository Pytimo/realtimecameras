#pragma once

#include "camera/scamerastate.h"
#include "types/rtc_types.h"
#include "viewport/cviewport.h"

#include <map>
#include <memory>
#include <vector>

namespace rtc {

class CCameraManager;
class CCameraShakeManager;

/// Owns the viewports. Deletion is deferred: deleteViewport() queues a handle so the render
/// layer can release its resources before the viewport itself is destroyed.
class CViewportManager
{
public:
    using TViewportMap  = std::map<TViewportHandle, std::unique_ptr<CViewport>>;
    using TDeletionList = std::vector<TViewportHandle>;

    CViewportManager()                                   = default;
    CViewportManager(CViewportManager const&)            = delete;
    CViewportManager& operator=(CViewportManager const&) = delete;

    TViewportHandle createViewport(SViewportInfo const& viewportInfo, TCameraId cameraId, bool active);
    void            deleteViewport(TViewportHandle handle);

    /// Evaluates every active viewport (camera hand-over, transitions, shake).
    void update(CCameraManager& cameraManager, CCameraShakeManager const* shakeManager, float deltaTime);

    void setActive(TViewportHandle handle, bool active);
    void setCamera(TViewportHandle handle, TCameraId cameraId, STransition const& transition = STransition::cut());

    [[nodiscard]] CViewport*       getViewport(TViewportHandle handle);
    [[nodiscard]] CViewport const* getViewport(TViewportHandle handle) const;

    [[nodiscard]] TViewportMap&        getViewportMap() { return mViewportMap; }
    [[nodiscard]] TViewportMap const&  getViewportMap() const { return mViewportMap; }
    [[nodiscard]] TDeletionList const& getDeletionList() const { return mDeletionList; }

    /// Destroys the viewports queued by deleteViewport(). Used by CRenderManager.
    void clearDeletionList();

private:
    void removeViewport(TViewportHandle handle);

    TViewportMap    mViewportMap;
    TDeletionList   mDeletionList;
    TViewportHandle mHandleCounter = kInvalidViewportHandle;
};

} // namespace rtc
