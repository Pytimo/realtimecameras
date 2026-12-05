#pragma once

#include "input/scontrollerdata.h"

#include <array>
#include <cstddef>

namespace rtc {

/// Holds the logical controller state for every player. Filled by CInputManager once per
/// frame and read by game and camera code.
class CControlManager
{
public:
    enum EControllerId
    {
        kControllerId_0,
        kControllerId_1,
        kControllerId_2,
        kControllerId_3,

        kMaxControllers,
        kControllerId_None = -1,
    };

    CControlManager()                                  = default;
    CControlManager(CControlManager const&)            = delete;
    CControlManager& operator=(CControlManager const&) = delete;

    [[nodiscard]] SControllerData& getControllerData(int const index)
    {
        return mControllerData.at(static_cast<std::size_t>(index));
    }

    [[nodiscard]] SControllerData const& getControllerData(int const index) const
    {
        return mControllerData.at(static_cast<std::size_t>(index));
    }

    /// Controller state for @p index, or an idle controller for kControllerId_None.
    [[nodiscard]] SControllerData const& getControllerDataOrIdle(int index) const;

private:
    std::array<SControllerData, kMaxControllers> mControllerData{};
};

} // namespace rtc
