# Tests for this plugin. They run with `ctest` from the build folder.
#
# DspTests:    the sound code on its own (fast).
# SafetyTests: the shared output safety stage on its own (fast).
# RenderTest:  the whole plugin, rendering audio offline with every knob at
#              its extremes and at random settings, checking the output is
#              never silent or NaN and never trips the safety stage.
#              (Effects have no fixed ceiling: a clean hot signal passes
#              through at its own level.)

add_executable(${PROJECT_NAME}DspTests DspTests.cpp)
target_include_directories(${PROJECT_NAME}DspTests PRIVATE ../Source)
target_compile_features(${PROJECT_NAME}DspTests PRIVATE cxx_std_17)
add_test(NAME DspTests COMMAND ${PROJECT_NAME}DspTests)

add_executable(${PROJECT_NAME}SafetyTests ../../../shared/OutputSafetyTests.cpp)
target_compile_features(${PROJECT_NAME}SafetyTests PRIVATE cxx_std_17)
add_test(NAME SafetyTests COMMAND ${PROJECT_NAME}SafetyTests)

add_executable(${PROJECT_NAME}RenderTest RenderTest.cpp)
# The render test uses the plugin's own compiled code (the ${PROJECT_NAME}
# library JUCE makes), so it needs the same include folders and settings.
target_include_directories(${PROJECT_NAME}RenderTest PRIVATE
    ../Source
    $<TARGET_PROPERTY:${PROJECT_NAME},INCLUDE_DIRECTORIES>)
target_compile_definitions(${PROJECT_NAME}RenderTest PRIVATE
    $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_DEFINITIONS>)
target_compile_features(${PROJECT_NAME}RenderTest PRIVATE cxx_std_17)
target_link_libraries(${PROJECT_NAME}RenderTest PRIVATE ${PROJECT_NAME})
add_test(NAME RenderTest COMMAND ${PROJECT_NAME}RenderTest)
