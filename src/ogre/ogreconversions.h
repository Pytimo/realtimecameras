#pragma once

// Conversions between the camera system's math types and OGRE's. OGRE uses the same
// conventions as the camera system (right-handed, +Y up, cameras look down -Z), so these are
// straight copies. A port to an engine with different conventions puts its axis swaps here.

#include "math/angle.h"
#include "math/colour.h"
#include "math/quaternion.h"
#include "math/shapes.h"
#include "math/vector3.h"

#include <OgreAxisAlignedBox.h>
#include <OgreColourValue.h>
#include <OgreMath.h>
#include <OgreQuaternion.h>
#include <OgreVector.h>

namespace rtc {

[[nodiscard]] inline Ogre::Vector3 toOgre(Vector3 const& v)
{
    return {v.x, v.y, v.z};
}

[[nodiscard]] inline Vector3 fromOgre(Ogre::Vector3 const& v)
{
    return {v.x, v.y, v.z};
}

[[nodiscard]] inline Ogre::Quaternion toOgre(Quaternion const& q)
{
    return {q.w, q.x, q.y, q.z};
}

[[nodiscard]] inline Quaternion fromOgre(Ogre::Quaternion const& q)
{
    return {q.w, q.x, q.y, q.z};
}

[[nodiscard]] inline Ogre::Radian toOgre(Angle const angle)
{
    return Ogre::Radian(angle.valueRadians());
}

[[nodiscard]] inline Angle fromOgre(Ogre::Radian const angle)
{
    return Angle::radians(angle.valueRadians());
}

[[nodiscard]] inline Ogre::ColourValue toOgre(ColourValue const& c)
{
    return Ogre::ColourValue(c.r, c.g, c.b, c.a);
}

[[nodiscard]] inline Ogre::AxisAlignedBox toOgre(AxisAlignedBox const& box)
{
    return box.isNull() ? Ogre::AxisAlignedBox() : Ogre::AxisAlignedBox(toOgre(box.getMinimum()), toOgre(box.getMaximum()));
}

[[nodiscard]] inline AxisAlignedBox fromOgre(Ogre::AxisAlignedBox const& box)
{
    return box.isFinite() ? AxisAlignedBox(fromOgre(box.getMinimum()), fromOgre(box.getMaximum())) : AxisAlignedBox();
}

} // namespace rtc
