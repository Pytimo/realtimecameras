#pragma once

#include "ogre/crendermanager.h"
#include "ogre/crtcapplication.h"
#include "types/rtc_types.h"

#include <memory>
#include <vector>

/// Sample 0: multiple viewports.
///
/// Starts with one first-person camera filling the window. Enter adds cameras (up to four)
/// and Backspace removes them; the viewports re-tile into a split screen as cameras come and
/// go. Only the focused viewport (Tab, or click) receives input.
class CSample0Application final : public rtc::CRtcApplication
{
public:
    explicit CSample0Application(rtc::SApplicationConfig config);

protected:
    void createScene() override;
    void destroyScene() override;
    bool frameUpdate(float deltaTime) override;
    void drawUi() override;
    void onKeyPressed(rtc::EKey key) override;

private:
    static constexpr int kMaxCameras = 4;

    using TViewportList = std::vector<rtc::TViewportHandle>;

    [[nodiscard]] rtc::SViewportInfo getViewportInfo(int index, int numCameras) const;

    void addCamera();
    void removeCamera();
    void updateActiveViewports();
    void setFocus(int index);
    void focusViewportUnderCursor();

    std::unique_ptr<rtc::CRenderManager> mRenderManager;
    TViewportList                        mViewportList;
    int                                  mNumCameras      = 0;
    int                                  mFocusedViewport = 0;
};
