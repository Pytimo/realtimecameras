#pragma once

namespace Ogre {
class SceneManager;
}

namespace rtc::demo {

/// The scene from the original samples: a ninja on a rock floor lit by a red point light,
/// a yellow directional light and a blue spotlight, with stencil shadows. Units are OGRE's
/// sample units (the ninja is about 200 tall).
void createNinjaScene(Ogre::SceneManager& sceneManager);

} // namespace rtc::demo
