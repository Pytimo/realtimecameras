#pragma once

#include "game/cgameentity.h"

#include "math/shapes.h"
#include "math/vector3.h"

namespace rtc {

/// A designer-placed volume that asks a game system to change behaviour while a subject is
/// inside it. Overlapping hints are resolved by priority (higher wins).
class CGameHint : public CGameEntity
{
public:
    enum class EShape
    {
        Box,
        Sphere,
    };

    CGameHint(std::string name, AxisAlignedBox const& box, int priority = 0);
    CGameHint(std::string name, Sphere const& sphere, int priority = 0);

    /// True when @p position is inside the volume grown by @p margin.
    [[nodiscard]] bool contains(Vector3 const& position, float margin = 0.0f) const;

    [[nodiscard]] EShape                getShape() const { return mShape; }
    [[nodiscard]] AxisAlignedBox const& getBox() const { return mBox; }
    [[nodiscard]] Sphere const&         getSphere() const { return mSphere; }
    [[nodiscard]] int                   getPriority() const { return mPriority; }
    [[nodiscard]] bool                  isEnabled() const { return mEnabled; }

    void setPriority(int const priority) { mPriority = priority; }
    void setEnabled(bool const enabled) { mEnabled = enabled; }

private:
    EShape         mShape;
    AxisAlignedBox mBox;
    Sphere         mSphere;
    int            mPriority = 0;
    bool           mEnabled  = true;
};

} // namespace rtc
