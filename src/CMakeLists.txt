# -----------------------------------------------------------------------------
# rtc: the camera system. Standard C++20 only, no third-party dependencies.
# Everything here except src/ogre can be moved to another engine unchanged.
# -----------------------------------------------------------------------------
add_library(rtc STATIC
    types/rtc_types.h

    math/vector3.h
    math/quaternion.h
    math/angle.h
    math/shapes.h
    math/colour.h
    math/rtc_math.h
    math/rtc_math.cpp
    math/ccatmullromspline.h
    math/ccatmullromspline.cpp

    camera/scamerastate.h
    camera/scamerastate.cpp
    camera/cgamecamera.h
    camera/cgamecamera.cpp
    camera/cfirstpersoncamera.h
    camera/cfirstpersoncamera.cpp
    camera/cthirdpersoncamera.h
    camera/cthirdpersoncamera.cpp
    camera/corbitcamera.h
    camera/corbitcamera.cpp
    camera/csplinecamera.h
    camera/csplinecamera.cpp
    camera/cstationarycamera.h
    camera/cstationarycamera.cpp
    camera/ccameramanager.h
    camera/ccameramanager.cpp
    camera/ccamerashakemanager.h
    camera/ccamerashakemanager.cpp
    camera/ccamerahint.h
    camera/ccamerahintmanager.h
    camera/ccamerahintmanager.cpp

    collision/ccollisionworld.h
    collision/ccollisionworld.cpp

    debug/idebugdraw.h
    debug/idebugdraw.cpp

    game/cgameentity.h
    game/cgameentity.cpp
    game/cactor.h
    game/cgamehint.h
    game/cgamehint.cpp
    game/cgamehintmanager.h

    input/inputcodes.h
    input/scontrollerdata.h
    input/ccontrolmanager.h
    input/ccontrolmanager.cpp
    input/cinputmanager.h
    input/cinputmanager.cpp

    viewport/cviewport.h
    viewport/cviewport.cpp
    viewport/cviewportmanager.h
    viewport/cviewportmanager.cpp
)
add_library(rtc::rtc ALIAS rtc)
target_include_directories(rtc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(rtc PUBLIC cxx_std_20)
set_target_properties(rtc PROPERTIES FOLDER "Library")

# -----------------------------------------------------------------------------
# rtc_ogre: the OGRE 14 adapter. Applies camera system output to OGRE viewports and cameras,
# draws debug lines, translates OgreBites/SDL2 input, and hosts the demos' application
# framework (window, Dear ImGui). This is the part to rewrite when porting to another engine.
# -----------------------------------------------------------------------------
if(RTC_BUILD_DEMOS)
    add_library(rtc_ogre STATIC
        ogre/ogreconversions.h
        ogre/ogrebitesinput.h
        ogre/ogrebitesinput.cpp
        ogre/crendermanager.h
        ogre/crendermanager.cpp
        ogre/cogredebugdraw.h
        ogre/cogredebugdraw.cpp
        ogre/crtcapplication.h
        ogre/crtcapplication.cpp
    )
    add_library(rtc::ogre ALIAS rtc_ogre)
    target_link_libraries(rtc_ogre PUBLIC rtc OgreBites OgreOverlay OgreRTShaderSystem OgreMain)
    set_target_properties(rtc_ogre PROPERTIES FOLDER "Library")
endif()
