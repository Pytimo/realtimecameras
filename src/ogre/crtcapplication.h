#pragma once

#include "input/cinputmanager.h"
#include "input/inputcodes.h"

#include <OgreApplicationContext.h>
#include <OgreInput.h>

#include <memory>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace Ogre {
class Camera;
class ImGuiOverlay;
class SceneManager;
class Viewport;
} // namespace Ogre

namespace rtc {

/// Start-up options, mostly from the command line (run a demo with --help to list them).
struct SApplicationConfig
{
    std::string title  = "Real-Time Cameras";
    unsigned    width  = 1600;
    unsigned    height = 900;

    std::string renderSystem; ///< "d3d11", "gl" or "vulkan"; empty picks the platform default.
    bool        fullScreen       = false;
    bool        vsync            = true;
    int         fsaa             = 4;
    bool        showConfigDialog = false;

    // Automation, used for smoke tests and screenshots.
    float       exitAfterSeconds = 0.0f; ///< Quit after this much (simulated) time; 0 runs until closed.
    std::string captureDirectory;        ///< Save screenshots here.
    float       captureInterval = 0.0f;  ///< Seconds between screenshots; 0 captures once, at exit.
    float       fixedTimeStep   = 0.0f;  ///< Simulate fixed steps instead of wall-clock time.

    /// Options the framework does not recognise, for the demo to interpret (e.g. --tour).
    std::vector<std::string> extraArguments;

    /// Parses argv. Returns false (with a message in @p error) on bad input or --help.
    bool               parseCommandLine(int argc, char** argv, std::string& error);
    [[nodiscard]] bool hasArgument(std::string_view argument) const;
};

/// Shows an error to the user: a message box for interactive runs, stderr otherwise.
void reportError(std::string const& message, bool interactive);

/// Base class for the demos. Wraps OgreBites (window, input via SDL2, resources, RT Shader
/// System) and Dear ImGui, and runs the frame loop:
///
///     input -> frameUpdate() (game, cameras, viewports) -> drawUi() -> render
///
/// Subclasses implement createScene(), frameUpdate() and optionally drawUi().
class CRtcApplication : public OgreBites::ApplicationContext, public OgreBites::InputListener
{
public:
    explicit CRtcApplication(SApplicationConfig config);
    ~CRtcApplication() override;

    /// Runs the application to completion and returns the process exit code.
    int run();

protected:
    // --- Hooks -------------------------------------------------------------------------
    virtual void createScene() = 0;
    /// Release scene-dependent objects. Called before OGRE shuts down.
    virtual void destroyScene() {}
    /// Advance the simulation; return false to quit.
    virtual bool frameUpdate(float deltaTime) = 0;
    /// Issue ImGui calls.
    virtual void drawUi() {}
    /// A key press that the UI did not consume.
    virtual void onKeyPressed(EKey /*key*/) {}

    // --- Services ----------------------------------------------------------------------
    [[nodiscard]] Ogre::SceneManager&       getSceneManager() const { return *mSceneManager; }
    [[nodiscard]] CInputManager&            getInputManager() { return mInputManager; }
    [[nodiscard]] SApplicationConfig const& getConfig() const { return mConfig; }
    [[nodiscard]] bool                      isAutomated() const { return mConfig.exitAfterSeconds > 0.0f; }
    [[nodiscard]] float                     getElapsedTime() const { return mElapsedTime; }

    void requestQuit() { mQuitRequested = true; }

    /// Mouse capture: hides the cursor and turns all mouse movement into camera look.
    void               setMouseCaptured(bool captured);
    [[nodiscard]] bool isMouseCaptured() const { return mInputManager.isMouseCaptured(); }

    // --- UI helpers --------------------------------------------------------------------
    /// Frame rate and renderer, top-right.
    void drawStatsOverlay();
    /// A small "key: action" help panel anchored to the bottom-left corner.
    void drawControlsPanel(std::span<std::pair<char const*, char const*> const> controls,
                           char const*                                          title = "Controls");

private:
    // OgreBites overrides
    void                        setup() override;
    bool                        oneTimeConfig() override;
    OgreBites::NativeWindowPair createWindow(Ogre::String const& name, uint32_t width, uint32_t height,
                                             Ogre::NameValuePairList miscParams) override;
    bool                        frameStarted(Ogre::FrameEvent const& event) override;
    bool                        frameRenderingQueued(Ogre::FrameEvent const& event) override;
    void                        windowFocusChange(Ogre::RenderWindow* window) override;

    // Input: the UI sees every event first; the game only sees what the UI didn't claim.
    bool keyPressed(OgreBites::KeyboardEvent const& event) override;
    bool keyReleased(OgreBites::KeyboardEvent const& event) override;
    bool mouseMoved(OgreBites::MouseMotionEvent const& event) override;
    bool mouseWheelRolled(OgreBites::MouseWheelEvent const& event) override;
    bool mousePressed(OgreBites::MouseButtonEvent const& event) override;
    bool mouseReleased(OgreBites::MouseButtonEvent const& event) override;
    bool textInput(OgreBites::TextInputEvent const& event) override;
    bool axisMoved(OgreBites::AxisEvent const& event) override;
    bool buttonPressed(OgreBites::ButtonEvent const& event) override;
    bool buttonReleased(OgreBites::ButtonEvent const& event) override;

    void setupImGui();
    void createUiViewport();
    void captureScreenshot();

    SApplicationConfig  mConfig;
    CInputManager       mInputManager;
    Ogre::SceneManager* mSceneManager = nullptr;
    Ogre::ImGuiOverlay* mImGuiOverlay = nullptr;
    Ogre::Camera*       mUiCamera     = nullptr;
    Ogre::Viewport*     mUiViewport   = nullptr;

    bool  mSceneCreated  = false;
    bool  mQuitRequested = false;
    float mElapsedTime   = 0.0f;
    float mNextCapture   = 0.0f;
    int   mCaptureIndex  = 0;
    bool  mExitPending   = false;
};

} // namespace rtc
