#pragma once

#include "camera/scamerastate.h"

#include <cstdint>

namespace rtc {

struct SShakeSettings
{
    Angle maxYaw         = Angle::degrees(4.0f);
    Angle maxPitch       = Angle::degrees(4.0f);
    Angle maxRoll        = Angle::degrees(6.0f);
    float maxOffset      = 0.12f; ///< Positional shake, in world units.
    float frequency      = 14.0f; ///< How fast the noise is sampled (Hz-ish).
    float decayPerSecond = 1.0f;  ///< Trauma lost per second.
    float exponent       = 2.0f;  ///< Shake = trauma^exponent: small hits stay subtle.
};

/// Trauma-based camera shake.
///
/// Gameplay events add trauma in [0, 1]. Trauma decays over time, and the shake strength is
/// trauma raised to an exponent, which keeps small impacts subtle and big ones violent.
/// The motion comes from smooth gradient noise rather than random jitter, so it reads as a
/// physical jolt instead of a broken signal. Shake is layered on top of a camera's output
/// and never feeds back into camera logic.
class CCameraShakeManager
{
public:
    void addTrauma(float amount);
    void setTrauma(float trauma);
    void reset();

    [[nodiscard]] float getTrauma() const { return mTrauma; }
    [[nodiscard]] float getShakeAmount() const;

    void update(float deltaTime);

    /// Returns @p state with shake applied; @p scale lets individual viewports opt down.
    [[nodiscard]] SCameraState apply(SCameraState const& state, float scale = 1.0f) const;

    [[nodiscard]] SShakeSettings&       settings() { return mSettings; }
    [[nodiscard]] SShakeSettings const& settings() const { return mSettings; }
    void                                setSeed(std::uint32_t const seed) { mSeed = seed; }

private:
    SShakeSettings mSettings;
    float          mTrauma = 0.0f;
    float          mTime   = 0.0f;
    std::uint32_t  mSeed   = 0x5EED;
};

} // namespace rtc
