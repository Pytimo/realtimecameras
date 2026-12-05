#pragma once

#include "game/cgamehint.h"

#include <concepts>
#include <memory>
#include <string_view>
#include <vector>

namespace rtc {

/// Owns a set of hints and picks the one that applies at a position.
///
/// Selection rules:
///   * only enabled hints that contain the position are considered;
///   * the highest priority wins;
///   * on a tie, the hint that is already active wins (stability), then the earliest added;
///   * the active hint is tested with an extra @p stickyMargin so a subject standing on its
///     boundary does not flicker in and out (hysteresis).
template <std::derived_from<CGameHint> THint>
class CGameHintManager
{
public:
    CGameHintManager()          = default;
    virtual ~CGameHintManager() = default;

    CGameHintManager(CGameHintManager const&)            = delete;
    CGameHintManager& operator=(CGameHintManager const&) = delete;

    /// Adds a hint. The returned reference stays valid until the hint is removed.
    THint& addHint(THint hint)
    {
        mHints.push_back(std::make_unique<THint>(std::move(hint)));
        return *mHints.back();
    }

    bool removeHint(std::string_view const name)
    {
        for (auto it = mHints.begin(); it != mHints.end(); ++it)
        {
            if ((*it)->getName() == name)
            {
                onHintRemoved(**it);
                mHints.erase(it);
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] THint* findHint(std::string_view const name) const
    {
        for (auto const& hint : mHints)
        {
            if (hint->getName() == name)
            {
                return hint.get();
            }
        }
        return nullptr;
    }

    [[nodiscard]] std::vector<std::unique_ptr<THint>> const& getHints() const { return mHints; }

    [[nodiscard]] THint const* findBestHint(Vector3 const& position, THint const* current,
                                            float const stickyMargin) const
    {
        THint const* best = nullptr;
        for (auto const& hint : mHints)
        {
            if (!hint->isEnabled())
            {
                continue;
            }
            float const margin = hint.get() == current ? stickyMargin : 0.0f;
            if (!hint->contains(position, margin))
            {
                continue;
            }
            bool const better = best == nullptr || hint->getPriority() > best->getPriority() ||
                                (hint->getPriority() == best->getPriority() && hint.get() == current);
            if (better)
            {
                best = hint.get();
            }
        }
        return best;
    }

protected:
    /// Lets derived managers forget a hint before it is destroyed.
    virtual void onHintRemoved(THint const& /*hint*/) {}

private:
    std::vector<std::unique_ptr<THint>> mHints;
};

} // namespace rtc
