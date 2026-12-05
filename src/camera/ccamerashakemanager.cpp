#include "camera/ccamerashakemanager.h"

#include "math/rtc_math.h"

#include <algorithm>
#include <cmath>

namespace rtc {

//------------------------------------------------------------------------------------------
void CCameraShakeManager::addTrauma(float const amount)
{
    mTrauma = math::clamp01(mTrauma + amount);
}
//------------------------------------------------------------------------------------------
void CCameraShakeManager::setTrauma(float const trauma)
{
    mTrauma = math::clamp01(trauma);
}
//------------------------------------------------------------------------------------------
void CCameraShakeManager::reset()
{
    mTrauma = 0.0f;
    mTime   = 0.0f;
}
//------------------------------------------------------------------------------------------
float CCameraShakeManager::getShakeAmount() const
{
    return std::pow(mTrauma, mSettings.exponent);
}
//------------------------------------------------------------------------------------------
void CCameraShakeManager::update(float const deltaTime)
{
    mTime += deltaTime;
    mTrauma = std::max(0.0f, mTrauma - mSettings.decayPerSecond * deltaTime);
}
//------------------------------------------------------------------------------------------
SCameraState CCameraShakeManager::apply(SCameraState const& state, float const scale) const
{
    float const amount = getShakeAmount() * scale;
    if (amount <= 0.0f)
    {
        return state;
    }

    float const t = mTime * mSettings.frequency;
    auto noise    = [this, t](std::uint32_t const channel) { return math::gradientNoise(t, mSeed + channel * 7919u); };

    Angle const   yaw         = mSettings.maxYaw * (amount * noise(0));
    Angle const   pitch       = mSettings.maxPitch * (amount * noise(1));
    Angle const   roll        = mSettings.maxRoll * (amount * noise(2));
    Vector3 const localOffset = Vector3(noise(3), noise(4), noise(5)) * (mSettings.maxOffset * amount);

    SCameraState shaken = state;
    shaken.orientation  = state.orientation * Quaternion(yaw, Vector3::UNIT_Y) * Quaternion(pitch, Vector3::UNIT_X) *
                         Quaternion(roll, Vector3::UNIT_Z);
    shaken.orientation.normalise();
    shaken.position += state.orientation * localOffset;
    return shaken;
}

} // namespace rtc
