#include "input/ccontrolmanager.h"

namespace rtc {

//------------------------------------------------------------------------------------------
SControllerData const& CControlManager::getControllerDataOrIdle(int const index) const
{
    static SControllerData const kIdle{};
    if (index < 0 || index >= kMaxControllers)
    {
        return kIdle;
    }
    return mControllerData[static_cast<std::size_t>(index)];
}

} // namespace rtc
