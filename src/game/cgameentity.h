#pragma once

#include <string>
#include <utility>

namespace rtc {

/// Base for named objects in the game world.
class CGameEntity
{
public:
    explicit CGameEntity(std::string name = {})
        : mName(std::move(name))
    {
    }
    virtual ~CGameEntity();

    CGameEntity(CGameEntity const&)            = default;
    CGameEntity& operator=(CGameEntity const&) = default;
    CGameEntity(CGameEntity&&)                 = default;
    CGameEntity& operator=(CGameEntity&&)      = default;

    [[nodiscard]] std::string const& getName() const { return mName; }
    void                             setName(std::string name) { mName = std::move(name); }

private:
    std::string mName;
};

} // namespace rtc
