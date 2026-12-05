#include "ogre/crtcapplication.h"

#include "ogre/ogrebitesinput.h"

#include <Ogre.h>
#include <OgreImGuiOverlay.h>
#include <OgreOverlayManager.h>
#include <OgreOverlaySystem.h>
#include <OgreRTShaderSystem.h>
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <optional>

#ifdef _WIN32
#include <windows.h>
#endif

namespace rtc {

namespace {

constexpr unsigned short kUiZOrder = 10000;

char const* const kUsage =
    "Options:\n"
    "  --rendersystem <d3d11|gl|vulkan>  Choose the renderer (default: d3d11 on Windows, else gl)\n"
    "  --config                          Show OGRE's renderer configuration dialog\n"
    "  --width <pixels>, --height <pixels>\n"
    "  --fullscreen                      Start full screen\n"
    "  --no-vsync                        Don't wait for vertical sync\n"
    "  --fsaa <samples>                  Multisample anti-aliasing (default 4)\n"
    "\n"
    "Automation (smoke tests, screenshots):\n"
    "  --exit-after <seconds>            Quit after this much simulated time\n"
    "  --capture <directory>             Save screenshots (at exit, or every --capture-interval)\n"
    "  --capture-interval <seconds>\n"
    "  --fixed-step <seconds>            Advance the simulation by a fixed step each frame\n";

std::string toLower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char const c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

std::optional<std::string> renderSystemName(std::string const& shortName)
{
    std::string const name = toLower(shortName);
    if (name == "d3d11" || name == "dx11" || name == "direct3d11")
    {
        return "Direct3D11 Rendering Subsystem";
    }
    if (name == "gl" || name == "gl3" || name == "gl3plus" || name == "opengl")
    {
        return "OpenGL 3+ Rendering Subsystem";
    }
    if (name == "vulkan" || name == "vk")
    {
        return "Vulkan Rendering Subsystem";
    }
    return std::nullopt;
}

std::filesystem::path executableDirectory()
{
#ifdef _WIN32
    wchar_t     buffer[MAX_PATH * 4];
    DWORD const length = GetModuleFileNameW(nullptr, buffer, static_cast<DWORD>(std::size(buffer)));
    if (length > 0 && length < std::size(buffer))
    {
        return std::filesystem::path(buffer).parent_path();
    }
#elif defined(__linux__)
    std::error_code error;
    auto const      path = std::filesystem::read_symlink("/proc/self/exe", error);
    if (!error)
    {
        return path.parent_path();
    }
#endif
    return std::filesystem::current_path();
}

std::string fileSlug(std::string const& title)
{
    std::string slug;
    for (unsigned char const c : title)
    {
        slug.push_back(std::isalnum(c) ? static_cast<char>(std::tolower(c)) : '_');
    }
    return slug;
}

} // namespace
//------------------------------------------------------------------------------------------
bool SApplicationConfig::parseCommandLine(int const argc, char** const argv, std::string& error)
{
    for (int i = 1; i < argc; ++i)
    {
        std::string const argument = argv[i];
        auto              value    = [&]() -> std::string {
            if (i + 1 >= argc)
            {
                throw std::invalid_argument(argument + " needs a value");
            }
            return argv[++i];
        };

        try
        {
            if (argument == "--help" || argument == "-h" || argument == "/?")
            {
                error = kUsage;
                return false;
            }
            else if (argument == "--rendersystem")
            {
                renderSystem = value();
                if (!renderSystemName(renderSystem))
                {
                    error = "Unknown render system '" + renderSystem + "'.\n\n" + kUsage;
                    return false;
                }
            }
            else if (argument == "--config")
            {
                showConfigDialog = true;
            }
            else if (argument == "--fullscreen")
            {
                fullScreen = true;
            }
            else if (argument == "--no-vsync")
            {
                vsync = false;
            }
            else if (argument == "--width")
            {
                width = static_cast<unsigned>(std::stoul(value()));
            }
            else if (argument == "--height")
            {
                height = static_cast<unsigned>(std::stoul(value()));
            }
            else if (argument == "--fsaa")
            {
                fsaa = std::stoi(value());
            }
            else if (argument == "--exit-after")
            {
                exitAfterSeconds = std::stof(value());
            }
            else if (argument == "--capture")
            {
                captureDirectory = value();
            }
            else if (argument == "--capture-interval")
            {
                captureInterval = std::stof(value());
            }
            else if (argument == "--fixed-step")
            {
                fixedTimeStep = std::stof(value());
            }
            else
            {
                extraArguments.push_back(argument);
            }
        }
        catch (std::exception const& exception)
        {
            error = std::string("Invalid command line: ") + exception.what() + "\n\n" + kUsage;
            return false;
        }
    }
    return true;
}
//------------------------------------------------------------------------------------------
bool SApplicationConfig::hasArgument(std::string_view const argument) const
{
    return std::find(extraArguments.begin(), extraArguments.end(), argument) != extraArguments.end();
}
//------------------------------------------------------------------------------------------
void reportError(std::string const& message, bool const interactive)
{
    std::fprintf(stderr, "%s\n", message.c_str());
    std::fflush(stderr);
#ifdef _WIN32
    if (interactive)
    {
        MessageBoxA(nullptr, message.c_str(), "Real-Time Cameras", MB_OK | MB_ICONERROR | MB_TASKMODAL);
    }
#else
    (void)interactive;
#endif
}
//------------------------------------------------------------------------------------------
CRtcApplication::CRtcApplication(SApplicationConfig config)
    : OgreBites::ApplicationContext(config.title)
    , mConfig(std::move(config))
{
    // Keep ogre.log and ogre.cfg next to the executable instead of in the user's documents.
    std::string home = executableDirectory().string();
    home.push_back(static_cast<char>(std::filesystem::path::preferred_separator));
    mFSLayer->setHomePath(home);
}
//------------------------------------------------------------------------------------------
CRtcApplication::~CRtcApplication() = default;
//------------------------------------------------------------------------------------------
int CRtcApplication::run()
{
    try
    {
        initApp();
        if (!getRenderWindow())
        {
            closeApp(); // the configuration dialog was cancelled
            return 1;
        }
        getRoot()->startRendering();
    }
    catch (std::exception const& exception)
    {
        reportError(std::string("The application stopped because of an error:\n\n") + exception.what(), !isAutomated());
        return 1;
    }

    if (mSceneCreated)
    {
        destroyScene();
        mSceneCreated = false;
    }
    closeApp();
    return 0;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::oneTimeConfig()
{
    if (mConfig.showConfigDialog)
    {
        return OgreBites::ApplicationContext::oneTimeConfig();
    }

    Ogre::Root&              root = *getRoot();
    std::vector<std::string> preferred;
    if (!mConfig.renderSystem.empty())
    {
        preferred.push_back(*renderSystemName(mConfig.renderSystem));
    }
    else
    {
#ifdef _WIN32
        preferred = {"Direct3D11 Rendering Subsystem", "OpenGL 3+ Rendering Subsystem", "Vulkan Rendering Subsystem"};
#else
        preferred = {"OpenGL 3+ Rendering Subsystem", "Vulkan Rendering Subsystem"};
#endif
    }

    Ogre::RenderSystem* renderSystem = nullptr;
    for (std::string const& name : preferred)
    {
        if ((renderSystem = root.getRenderSystemByName(name)) != nullptr)
        {
            break;
        }
    }
    if (!renderSystem)
    {
        OGRE_EXCEPT(Ogre::Exception::ERR_RENDERINGAPI_ERROR,
                    "None of the requested render systems is available (" + preferred.front() +
                        "). Check plugins.cfg next to the executable.",
                    "CRtcApplication::oneTimeConfig");
    }

    auto trySet = [renderSystem](char const* option, std::string const& setting) {
        try
        {
            renderSystem->setConfigOption(option, setting);
        }
        catch (Ogre::Exception const& exception)
        {
            Ogre::LogManager::getSingleton().logWarning(exception.getDescription());
        }
    };
    trySet("Full Screen", mConfig.fullScreen ? "Yes" : "No");
    trySet("VSync", mConfig.vsync ? "Yes" : "No");
    trySet("FSAA", std::to_string(mConfig.fsaa));

    root.setRenderSystem(renderSystem);
    return true;
}
//------------------------------------------------------------------------------------------
OgreBites::NativeWindowPair CRtcApplication::createWindow(Ogre::String const& name, uint32_t const width,
                                                          uint32_t const height, Ogre::NameValuePairList miscParams)
{
    if (mConfig.showConfigDialog)
    {
        return OgreBites::ApplicationContext::createWindow(name, width, height, std::move(miscParams));
    }
    miscParams["vsync"] = mConfig.vsync ? "true" : "false";
    miscParams["FSAA"]  = std::to_string(mConfig.fsaa);
    return OgreBites::ApplicationContext::createWindow(name, mConfig.width, mConfig.height, std::move(miscParams));
}
//------------------------------------------------------------------------------------------
void CRtcApplication::setup()
{
    OgreBites::ApplicationContext::setup(); // window, resources, RT Shader System

    mSceneManager = getRoot()->createSceneManager();
    Ogre::RTShader::ShaderGenerator::getSingleton().addSceneManager(mSceneManager);
    mSceneManager->addRenderQueueListener(getOverlaySystem());

    setupImGui();
    createUiViewport();
    addInputListener(this);

    createScene();
    mSceneCreated = true;
    mNextCapture  = mConfig.captureInterval;
}
//------------------------------------------------------------------------------------------
void CRtcApplication::setupImGui()
{
    mImGuiOverlay = initialiseImGui();

    ImGuiIO& io    = ImGui::GetIO();
    io.IniFilename = nullptr; // no imgui.ini next to the executable

#ifdef _WIN32
    if (char const* windows = std::getenv("WINDIR"))
    {
        std::filesystem::path const font = std::filesystem::path(windows) / "Fonts" / "segoeui.ttf";
        if (std::filesystem::exists(font))
        {
            io.Fonts->AddFontFromFileTTF(font.string().c_str(), 17.0f);
        }
    }
#endif

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark(&style);
    style.WindowRounding              = 6.0f;
    style.ChildRounding               = 4.0f;
    style.FrameRounding               = 4.0f;
    style.GrabRounding                = 4.0f;
    style.PopupRounding               = 4.0f;
    style.WindowBorderSize            = 0.0f;
    style.WindowPadding               = ImVec2(10.0f, 10.0f);
    style.ItemSpacing                 = ImVec2(8.0f, 5.0f);
    style.Colors[ImGuiCol_WindowBg].w = 0.86f;

    mImGuiOverlay->show();
}
//------------------------------------------------------------------------------------------
void CRtcApplication::createUiViewport()
{
    // The UI gets its own full-window viewport on top of everything. It draws no scene, so
    // ImGui renders exactly once regardless of how many scene viewports there are.
    mUiCamera = mSceneManager->createCamera("RTC/UiCamera");
    mSceneManager->getRootSceneNode()->createChildSceneNode("RTC/UiCamera")->attachObject(mUiCamera);

    mUiViewport = getRenderWindow()->addViewport(mUiCamera, kUiZOrder);
    mUiViewport->setClearEveryFrame(false);
    mUiViewport->setVisibilityMask(0);
    mUiViewport->setSkiesEnabled(false);
    mUiViewport->setShadowsEnabled(false);
    mUiViewport->setOverlaysEnabled(true);
    mUiViewport->setMaterialScheme(Ogre::RTShader::ShaderGenerator::DEFAULT_SCHEME_NAME);
}
//------------------------------------------------------------------------------------------
void CRtcApplication::setMouseCaptured(bool const captured)
{
    setWindowGrab(captured);
    mInputManager.setMouseCaptured(captured);
    ImGuiIO& io = ImGui::GetIO();
    if (captured)
    {
        io.ConfigFlags |= ImGuiConfigFlags_NoMouse;
    }
    else
    {
        io.ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::frameStarted(Ogre::FrameEvent const& event)
{
    OgreBites::ApplicationContext::frameStarted(event); // dispatches window and input events
    Ogre::ImGuiOverlay::NewFrame();

    float const deltaTime =
        mConfig.fixedTimeStep > 0.0f ? mConfig.fixedTimeStep : std::min(event.timeSinceLastFrame, 0.1f);
    mElapsedTime += deltaTime;

    mInputManager.update(deltaTime);
    if (mInputManager.getPrimaryController().wasPressed(kButton_ApplicationQuit))
    {
        mQuitRequested = true;
    }

    bool const keepRunning = frameUpdate(deltaTime);
    drawUi();

    if (!keepRunning)
    {
        mQuitRequested = true;
    }
    if (isAutomated() && mElapsedTime >= mConfig.exitAfterSeconds)
    {
        mExitPending = true; // render and capture this frame, then stop
    }
    return !mQuitRequested;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::frameRenderingQueued(Ogre::FrameEvent const& event)
{
    OgreBites::ApplicationContext::frameRenderingQueued(event);

    // The frame has been drawn but not presented yet, so the back buffer holds it.
    if (!mConfig.captureDirectory.empty())
    {
        bool const intervalDue = mConfig.captureInterval > 0.0f && mElapsedTime >= mNextCapture;
        if (intervalDue)
        {
            mNextCapture += mConfig.captureInterval;
        }
        if (intervalDue || mExitPending)
        {
            captureScreenshot();
        }
    }
    return !mExitPending;
}
//------------------------------------------------------------------------------------------
void CRtcApplication::captureScreenshot()
{
    std::filesystem::path const directory(mConfig.captureDirectory);
    std::filesystem::create_directories(directory);
    char fileName[128];
    std::snprintf(fileName, sizeof(fileName), "%s_%03d.png", fileSlug(mConfig.title).c_str(), mCaptureIndex++);
    std::string const path = (directory / fileName).string();
    getRenderWindow()->writeContentsToFile(path);
    std::printf("captured %s (t=%.2fs)\n", path.c_str(), mElapsedTime);
    std::fflush(stdout);
}
//------------------------------------------------------------------------------------------
void CRtcApplication::windowFocusChange(Ogre::RenderWindow* /*window*/)
{
    // Key releases that happen while unfocused never arrive; don't leave keys stuck down.
    mInputManager.releaseAll();
}
//------------------------------------------------------------------------------------------
// Input routing
//------------------------------------------------------------------------------------------
bool CRtcApplication::keyPressed(OgreBites::KeyboardEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->keyPressed(event);
    }
    if (!ImGui::GetIO().WantCaptureKeyboard && event.repeat == 0)
    {
        forwardKey(event, true, mInputManager);
        onKeyPressed(fromOgreBitesKey(event.keysym.sym));
    }
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::keyReleased(OgreBites::KeyboardEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->keyReleased(event);
    }
    forwardKey(event, false, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::mouseMoved(OgreBites::MouseMotionEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->mouseMoved(event);
    }
    forwardMouseMotion(event, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::mouseWheelRolled(OgreBites::MouseWheelEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->mouseWheelRolled(event);
    }
    if (isMouseCaptured() || !ImGui::GetIO().WantCaptureMouse)
    {
        forwardMouseWheel(event, mInputManager);
    }
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::mousePressed(OgreBites::MouseButtonEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->mousePressed(event);
    }
    if (isMouseCaptured() || !ImGui::GetIO().WantCaptureMouse)
    {
        forwardMouseButton(event, true, mInputManager);
    }
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::mouseReleased(OgreBites::MouseButtonEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->mouseReleased(event);
    }
    forwardMouseButton(event, false, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::textInput(OgreBites::TextInputEvent const& event)
{
    if (auto* ui = getImGuiInputListener())
    {
        ui->textInput(event);
    }
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::axisMoved(OgreBites::AxisEvent const& event)
{
    forwardGamepadAxis(event, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::buttonPressed(OgreBites::ButtonEvent const& event)
{
    forwardGamepadButton(event, true, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
bool CRtcApplication::buttonReleased(OgreBites::ButtonEvent const& event)
{
    forwardGamepadButton(event, false, mInputManager);
    return true;
}
//------------------------------------------------------------------------------------------
// UI helpers
//------------------------------------------------------------------------------------------
void CRtcApplication::drawStatsOverlay()
{
    ImGuiIO const& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 10.0f, 10.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                   ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;
    if (ImGui::Begin("##stats", nullptr, flags))
    {
        Ogre::RenderTarget::FrameStats const& stats = getRenderWindow()->getStatistics();
        ImGui::Text("%.0f fps  %.2f ms", stats.lastFPS, stats.lastFPS > 0.0f ? 1000.0f / stats.lastFPS : 0.0f);
        ImGui::TextDisabled("%s", getRoot()->getRenderSystem()->getName().c_str());
    }
    ImGui::End();
}
//------------------------------------------------------------------------------------------
void CRtcApplication::drawControlsPanel(std::span<std::pair<char const*, char const*> const> const controls,
                                        char const* const                                          title)
{
    ImGuiIO const& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(10.0f, io.DisplaySize.y - 10.0f), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGuiWindowFlags const flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoFocusOnAppearing;
    if (ImGui::Begin(title, nullptr, flags))
    {
        if (ImGui::BeginTable("##controls", 2, ImGuiTableFlags_SizingFixedFit))
        {
            for (auto const& [keys, action] : controls)
            {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextColored(ImVec4(1.0f, 0.82f, 0.4f, 1.0f), "%s", keys);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(action);
            }
            ImGui::EndTable();
        }
    }
    ImGui::End();
}

} // namespace rtc
