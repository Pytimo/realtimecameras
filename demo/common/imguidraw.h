#pragma once

#include <imgui.h>

namespace rtc::demo {

/// Draws the outline of a rectangle.
///
/// ImGui 1.92.8 swapped the last two parameters of ImDrawList::AddRect (thickness and
/// flags), and the OGRE 14 SDKs ship ImGui from both sides of that change (14.2 has 1.90,
/// 14.6 has 1.92), so call it through here.
inline void addRectOutline(ImDrawList& draw, ImVec2 const& min, ImVec2 const& max, ImU32 const colour,
                           float const thickness)
{
#if IMGUI_VERSION_NUM >= 19280
    draw.AddRect(min, max, colour, 0.0f, thickness, ImDrawFlags_None);
#else
    draw.AddRect(min, max, colour, 0.0f, ImDrawFlags_None, thickness);
#endif
}

} // namespace rtc::demo
