#include "camera/cgamecamera.h"

#include <array>

namespace rtc {

//------------------------------------------------------------------------------------------
char const* toString(ECameraType const type)
{
    switch (type)
    {
        case ECameraType::FirstPerson: return "First person";
        case ECameraType::ThirdPerson: return "Third person";
        case ECameraType::Orbit:       return "Orbit";
        case ECameraType::Spline:      return "Spline";
        case ECameraType::Stationary:  return "Stationary";
    }
    return "Unknown";
}
//------------------------------------------------------------------------------------------
std::span<ECameraType const> allCameraTypes()
{
    static constexpr std::array kTypes{
        ECameraType::FirstPerson, ECameraType::ThirdPerson, ECameraType::Orbit,
        ECameraType::Spline,      ECameraType::Stationary,
    };
    return kTypes;
}
//------------------------------------------------------------------------------------------
CGameCamera::CGameCamera(TCameraId const cameraId, std::string name, ECameraType const type)
    : mCameraId(cameraId)
    , mName(std::move(name))
    , mType(type)
{
}
//------------------------------------------------------------------------------------------
CGameCamera::~CGameCamera() = default;
//------------------------------------------------------------------------------------------
void CGameCamera::onActivate(SCameraState const& /*previous*/)
{
}
//------------------------------------------------------------------------------------------
void CGameCamera::drawDebug(IDebugDraw& /*draw*/) const
{
}

} // namespace rtc
