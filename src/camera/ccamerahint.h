#pragma once

#include "camera/scamerastate.h"
#include "game/cgamehint.h"
#include "types/rtc_types.h"

#include <optional>

namespace rtc {

/// A volume that asks for a specific camera while the subject is inside it.
///
/// The enter transition is used when this hint takes over. The optional exit transition is
/// used when the subject leaves it for a lower-priority hint or the default camera;
/// otherwise the destination's transition applies.
class CCameraHint : public CGameHint
{
public:
    CCameraHint(std::string name, AxisAlignedBox const& box, TCameraId cameraId, int priority = 0,
                STransition const&         enterTransition = STransition::blend(1.0f),
                std::optional<STransition> exitTransition  = std::nullopt)
        : CGameHint(std::move(name), box, priority)
        , mCameraId(cameraId)
        , mEnterTransition(enterTransition)
        , mExitTransition(exitTransition)
    {
    }

    CCameraHint(std::string name, Sphere const& sphere, TCameraId cameraId, int priority = 0,
                STransition const&         enterTransition = STransition::blend(1.0f),
                std::optional<STransition> exitTransition  = std::nullopt)
        : CGameHint(std::move(name), sphere, priority)
        , mCameraId(cameraId)
        , mEnterTransition(enterTransition)
        , mExitTransition(exitTransition)
    {
    }

    [[nodiscard]] TCameraId                         getCameraId() const { return mCameraId; }
    [[nodiscard]] STransition const&                getEnterTransition() const { return mEnterTransition; }
    [[nodiscard]] std::optional<STransition> const& getExitTransition() const { return mExitTransition; }

    void setCameraId(TCameraId const cameraId) { mCameraId = cameraId; }
    void setEnterTransition(STransition const& transition) { mEnterTransition = transition; }
    void setExitTransition(std::optional<STransition> const& transition) { mExitTransition = transition; }

private:
    TCameraId                  mCameraId;
    STransition                mEnterTransition;
    std::optional<STransition> mExitTransition;
};

} // namespace rtc
