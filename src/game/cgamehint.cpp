#include "game/cgamehint.h"

namespace rtc {

//------------------------------------------------------------------------------------------
CGameHint::CGameHint(std::string name, AxisAlignedBox const& box, int const priority)
    : CGameEntity(std::move(name))
    , mShape(EShape::Box)
    , mBox(box)
    , mPriority(priority)
{
}
//------------------------------------------------------------------------------------------
CGameHint::CGameHint(std::string name, Sphere const& sphere, int const priority)
    : CGameEntity(std::move(name))
    , mShape(EShape::Sphere)
    , mSphere(sphere)
    , mPriority(priority)
{
}
//------------------------------------------------------------------------------------------
bool CGameHint::contains(Vector3 const& position, float const margin) const
{
    switch (mShape)
    {
        case EShape::Box:
        {
            Vector3 const        grow(margin);
            AxisAlignedBox const grown(mBox.getMinimum() - grow, mBox.getMaximum() + grow);
            return grown.contains(position);
        }
        case EShape::Sphere:
        {
            float const radius = mSphere.getRadius() + margin;
            return position.squaredDistance(mSphere.getCenter()) <= radius * radius;
        }
    }
    return false;
}

} // namespace rtc
