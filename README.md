# Real-Time Cameras

Source code accompanying the book *Real-Time Cameras* by Mark Haigh-Hutchinson, updated
from its 2009 form (OGRE 1.6, OIS, Visual Studio 2005) to C++20, CMake and OGRE 14.

The camera system itself has **no dependencies**: everything under `src/` except `src/ogre`
is standard C++20 and can be moved into another engine unchanged. OGRE is used by a thin
adapter (`src/ogre`) and by the demos.

## What's in the box

| Path | What it is |
| --- | --- |
| `src/camera` | Camera behaviours, the camera manager, shake, and camera hints |
| `src/viewport` | Viewports: which camera they show, transitions between cameras, presentation settings |
| `src/collision` | The collision queries cameras need (`ICollisionWorld`) and a box-world implementation |
| `src/input` | Engine-neutral input: key/gamepad codes, bindings, per-frame controller state |
| `src/game` | Actors (what cameras follow) and the generic hint-volume manager |
| `src/math` | Vector, quaternion, angle, box/sphere, colour, damping, easing, noise, Catmull-Rom splines |
| `src/debug` | `IDebugDraw`, a line sink cameras use to show their internals |
| `src/ogre` | **The OGRE 14 adapter**: renders viewports, draws debug lines, translates input, hosts the demo framework |
| `demo/` | Three demos (below) |
| `tests/` | Unit tests for the camera system; they build and run without OGRE |

### Camera behaviours

* **First person**: free-flying camera, also the classic debug camera.
* **Third person**: chase camera with user orbit, automatic re-centring behind the direction of
  travel, velocity look-ahead, vertical damping and occlusion avoidance (snaps in front of
  walls, eases back out).
* **Orbit**: orbits a point or an actor, for turntables and overview cameras.
* **Spline**: a camera on a path. *Track* mode is a rail/dolly camera that stays level with
  its target; *timed* mode is a fly-through, optionally aiming along a second look-at spline.
* **Stationary**: fixed position, pans to track a target, optionally zooms to keep it framed.

### Around the cameras

* **Transitions**: viewports cut or blend between cameras with a choice of easing curves.
  When both cameras frame a subject, the blend orbits around the subject instead of passing
  through it. Retargeting mid-blend starts from what is on screen, so there is never a pop.
* **Camera hints**: designer-placed volumes (boxes or spheres) that take over the camera
  while the player is inside them. Hints have priorities (so they can nest), enter and exit
  transitions, and hysteresis so a player standing on a boundary doesn't cause flicker.
* **Camera shake**: trauma-based. Events add trauma, shake strength is trauma², and the
  motion comes from smooth noise. Each viewport can scale or opt out of it.
* **Split screen / picture-in-picture**: any number of viewports, each with its own camera,
  projection, clip planes, aspect override and visibility mask.

## Building

Requirements: Visual Studio 2022 (MSVC 14.3+), CMake 3.25+, and for the demos an OGRE 14
SDK (tested with 14.2.6 and 14.6.4): unpack `ogre-sdk-v14.x-msvc142-x64.zip` from
<https://github.com/OGRECave/ogre/releases>.

Tell CMake where the SDK is, either with the `OGRE_SDK` environment variable or with a
`CMakeUserPresets.json` next to `CMakePresets.json` (it is git-ignored):

```json
{
  "version": 6,
  "configurePresets": [
    { "name": "local", "inherits": "vs2022", "binaryDir": "${sourceDir}/build/vs2022",
      "cacheVariables": { "RTC_OGRE_SDK": "C:/path/to/ogre-sdk-v14.2.6-msvc142-x64" } }
  ],
  "buildPresets": [ { "name": "local-debug", "configurePreset": "local", "configuration": "Debug" } ],
  "testPresets": [ { "name": "local-debug", "configurePreset": "local", "configuration": "Debug" } ]
}
```

Then:

```powershell
cmake --preset local
cmake --build --preset local-debug
ctest --preset local-debug
```

Or open `build/vs2022/RealTimeCameras.sln`. The build copies the OGRE DLLs and generates
`plugins.cfg` / `resources.cfg` into `build/vs2022/bin/<Config>`, so the demos run from there
(or from Visual Studio) with no further setup.

To build just the camera library and its tests (no OGRE needed):

```powershell
cmake --preset core
cmake --build --preset core-debug
ctest --preset core
```

## Demos

All three demos accept `--help`. Useful options: `--rendersystem gl|d3d11|vulkan`,
`--width`/`--height`, `--fullscreen`, `--config` (OGRE's renderer dialog), and for automated
runs `--exit-after <s> --capture <dir> [--capture-interval <s>] [--fixed-step <s>]`, which
saves screenshots and quits.

* **sample_00**: multiple viewports. Enter adds a camera (up to four), Backspace removes
  one, and the window re-tiles. Tab or a click picks which viewport the keyboard and mouse
  control. `--cameras N` starts with N.
* **parameters**: field of view (Q/E), aspect ratio (Z/C), clip planes and
  perspective/orthographic projection, with a top-down inset that draws the frustum so you
  can see what each setting does.
* **showcase**: a small level with a playable character and a zone for each camera
  behaviour, joined by camera hints. It opens with a spline fly-through. Press V to cycle
  the director view (picture-in-picture, split, four-way monitor wall), which draws
  frustums, hint volumes, rails and collision rays. 1-8 pick a camera by hand, T runs a
  guided tour, F and X shake the camera, and the side panel exposes the tuning.
  `--skip-intro`, `--tour` and `--director off|pip|split|quad` are available for automation.

All demos: WASD/arrows to move, right mouse button to look, M to capture the mouse, Esc to quit.

## How a frame works

```
input events ──> CInputManager ──update()──> SControllerData (per player)
                                                   │
game update (move actors) ─────────────────────────┤
                                                   ▼
CCameraManager::update()      every camera turns its inputs into an SCameraState
CCameraHintManager::update()  pick a camera for each player's viewport from the hint volumes
CViewportManager::update()    hand-overs, transition blends, shake  ->  final SCameraState
                                                   │
engine adapter ────────────────────────────────────┘  apply each viewport's final state
```

Camera behaviours never touch renderer objects. They produce an `SCameraState` (position,
orientation, vertical FOV, optional focus point); viewports combine those states, and only
the adapter talks to the renderer.

## Porting to another engine

Copy `src/` without `src/ogre`. The library uses right-handed coordinates with +Y up, and
cameras look down their local -Z axis. If your engine differs (for example Z-up or
left-handed), convert in your adapter, as `src/ogre/ogreconversions.h` does for OGRE.

Your adapter needs to provide four things:

1. **Rendering viewports.** Own a `CCameraManager` and a `CViewportManager`, or copy
   `src/ogre/crendermanager.*`. Each frame, call `viewportManager.update(cameras,
   &cameras.getShakeManager(), dt)`. Then, for every active `CViewport`, place an engine
   camera at `getFinalState().position` / `.orientation` with `.fovY`, and apply the
   viewport's rectangle, clip planes, projection, aspect override, background colour and
   visibility mask. `checkUpdate()` tells you when the settings changed.
2. **Input.** Translate your input events to `EKey`, `EMouseButton`, `EGamepadAxis` and
   `EGamepadButton`, and call the matching `CInputManager` methods. Then call `update(dt)`
   once per frame. `src/ogre/ogrebitesinput.cpp` does this for SDL2 keycodes in about 150
   lines.
3. **Collision.** Implement `ICollisionWorld::sphereCast` on top of your physics engine, or
   use `CAabbCollisionWorld` for simple box worlds. Only the third-person camera needs it.
4. **Debug lines (optional).** Implement `IDebugDraw::line`; the shapes are built on top of
   it. `src/ogre/cogredebugdraw.cpp` is the OGRE version.

Game code feeds cameras through `CActor` (position, velocity, orientation, height), so your
own entity types only need to copy those fields into an actor each frame.

`src/ogre/crtcapplication.*` is the demos' application framework (window, Dear ImGui,
command line), not part of the camera system. A port doesn't need an equivalent.

## Notes on the update from 2009

* Unfinished pieces of the original code are now implemented: `CCameraHint`,
  `CCameraHintManager` (built on the generic `CGameHintManager`), `CCameraShakeManager` and
  `CActor`.
* OIS was replaced by OgreBites (SDL2). The old OGRE overlays were replaced by Dear ImGui,
  and the hand-written VS2005/VS2022 projects and batch files by CMake.
* The original samples used additive stencil shadows, which OGRE 14's shader-based
  renderers can't draw through the RT Shader System. Their scene uses texture shadows instead.
* OGRE's Direct3D 11 renderer clears the whole window when any viewport clears. The OGRE
  adapter works around this so stacked and split viewports render correctly on every
  renderer (see `CRenderManager`).
* The prebuilt OGRE SDK ships release binaries only, so every configuration, Debug
  included, links the release C++ runtime.

## License

This code is protected under the MIT License.

Copyright (c) 2009 Mark Haigh-Hutchinson

Permission is hereby granted, free of charge, to any person
obtaining a copy of this software and associated documentation
files (the "Software"), to deal in the Software without
restriction, including without limitation the rights to use,
copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following
conditions:

The above copyright notice and this permission notice shall be
included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
OTHER DEALINGS IN THE SOFTWARE.
