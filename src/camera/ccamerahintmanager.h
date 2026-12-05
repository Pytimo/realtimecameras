#pragma once

#include "camera/ccamerahint.h"
#include "game/cgamehintmanager.h"

#include <optional>

namespace rtc {

class CViewport;
class IDebugDraw;

/// Chooses a viewport's camera from designer-placed hint volumes.
///
/// Each frame the subject's position is tested against the hints. When the winning hint
/// changes, the viewport is retargeted with the appropriate transition. With no hint, the
/// default camera is used. One manager tracks one subject/viewport pair; split-screen games
/// use one per player and can share hint definitions.
class CCameraHintManager : public CGameHintManager<CCameraHint>
{
public:
    void setDefaultCamera(TCameraId cameraId, STransition const& transition = STransition::blend(1.0f));
    [[nodiscard]] TCameraId          getDefaultCamera() const { return mDefaultCamera; }
    [[nodiscard]] STransition const& getDefaultTransition() const { return mDefaultTransition; }

    /// Extra distance the subject must move outside the active hint before it lets go.
    void                setStickyMargin(float const margin) { mStickyMargin = margin; }
    [[nodiscard]] float getStickyMargin() const { return mStickyMargin; }

    /// When disabled, hints are ignored and the viewport is left alone (manual control).
    void               setEnabled(bool enabled);
    [[nodiscard]] bool isEnabled() const { return mEnabled; }

    /// Forces every hint change to use this transition (handy for comparing transitions).
    void setTransitionOverride(std::optional<STransition> const& transition) { mTransitionOverride = transition; }
    [[nodiscard]] std::optional<STransition> const& getTransitionOverride() const { return mTransitionOverride; }

    /// Evaluates the hints for @p subjectPosition and retargets @p viewport if needed.
    /// Returns true if the viewport's camera changed.
    bool update(Vector3 const& subjectPosition, CViewport& viewport);

    [[nodiscard]] CCameraHint const* getActiveHint() const { return mActiveHint; }

    void drawDebug(IDebugDraw& draw) const;

protected:
    void onHintRemoved(CCameraHint const& hint) override;

private:
    [[nodiscard]] STransition chooseTransition(CCameraHint const* from, CCameraHint const* to) const;

    CCameraHint const*         mActiveHint        = nullptr;
    TCameraId                  mDefaultCamera     = kInvalidCameraId;
    STransition                mDefaultTransition = STransition::blend(1.0f);
    std::optional<STransition> mTransitionOverride;
    float                      mStickyMargin = 0.75f;
    bool                       mEnabled      = true;
};

} // namespace rtc
