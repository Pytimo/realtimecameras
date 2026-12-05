#pragma once

#include "game/cgameentity.h"

#include "math/angle.h"
#include "math/quaternion.h"
#include "math/vector3.h"

#include <cmath>

namespace rtc {

/// A moving object in the world that cameras can follow or frame.
///
/// Game code owns and updates actors; cameras only read them. Actors face along their local
/// +Z axis.
class CActor : public CGameEntity
{
public:
    explicit CActor(std::string name = {})
        : CGameEntity(std::move(name))
    {
    }

    void setPosition(Vector3 const& position) { mPosition = position; }
    void setVelocity(Vector3 const& velocity) { mVelocity = velocity; }
    void setOrientation(Quaternion const& orientation) { mOrientation = orientation; }
    void setHeight(float const height) { mHeight = height; }
    void setRadius(float const radius) { mRadius = radius; }
    void setGrounded(bool const grounded) { mGrounded = grounded; }

    [[nodiscard]] Vector3 const&    getPosition() const { return mPosition; }
    [[nodiscard]] Vector3 const&    getVelocity() const { return mVelocity; }
    [[nodiscard]] Quaternion const& getOrientation() const { return mOrientation; }
    [[nodiscard]] float             getHeight() const { return mHeight; }
    [[nodiscard]] float             getRadius() const { return mRadius; }
    [[nodiscard]] bool              isGrounded() const { return mGrounded; }

    [[nodiscard]] Vector3 getForward() const { return mOrientation * Vector3::UNIT_Z; }

    /// Facing direction about +Y, in radians. 0 faces +Z.
    [[nodiscard]] float getHeading() const
    {
        Vector3 const forward = getForward();
        return std::atan2(forward.x, forward.z);
    }

private:
    Vector3    mPosition    = Vector3::ZERO; ///< Feet / ground contact point.
    Vector3    mVelocity    = Vector3::ZERO;
    Quaternion mOrientation = Quaternion::IDENTITY;
    float      mHeight      = 1.8f;
    float      mRadius      = 0.4f;
    bool       mGrounded    = true;
};

} // namespace rtc
