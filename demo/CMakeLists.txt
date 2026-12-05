add_library(rtc_demo_common STATIC
    common/demomain.h
    common/imguidraw.h
    common/ninjascene.h
    common/ninjascene.cpp
)
target_include_directories(rtc_demo_common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/common")
target_link_libraries(rtc_demo_common PUBLIC rtc_ogre)
set_target_properties(rtc_demo_common PROPERTIES FOLDER "Demos")

function(rtc_add_demo target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE rtc_demo_common)
    set_target_properties(${target} PROPERTIES FOLDER "Demos")
    if(WIN32)
        # A windowed application: no console window when started from Explorer.
        set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE TRUE)
        if(MSVC)
            target_link_options(${target} PRIVATE /ENTRY:mainCRTStartup)
        endif()
    endif()
    rtc_use_ogre_runtime(${target})
endfunction()

rtc_add_demo(sample_00
    sample_00/main.cpp
    sample_00/csample0application.h
    sample_00/csample0application.cpp
)

rtc_add_demo(parameters
    parameters/main.cpp
    parameters/cparametersapplication.h
    parameters/cparametersapplication.cpp
)

rtc_add_demo(showcase
    showcase/main.cpp
    showcase/cshowcaseapplication.h
    showcase/cshowcaseapplication.cpp
    showcase/cplayer.h
    showcase/cplayer.cpp
    showcase/cshowcaseworld.h
    showcase/cshowcaseworld.cpp
)
