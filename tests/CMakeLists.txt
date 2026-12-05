add_executable(rtc_tests
    rtc_test.h
    main.cpp
    test_math.cpp
    test_cameras.cpp
    test_managers.cpp
    test_math_types.cpp
    test_input.cpp
)
# Only the camera library: the tests build and run without OGRE or any other dependency.
target_link_libraries(rtc_tests PRIVATE rtc)
set_target_properties(rtc_tests PROPERTIES FOLDER "Tests")

add_test(NAME rtc_tests COMMAND rtc_tests)
