cmake_minimum_required(VERSION 3.22)
project(JLRemover VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(JUCE_DIR "${CMAKE_SOURCE_DIR}/deps/juce" CACHE PATH "JUCE 8")
set(ORT_DIR  "${CMAKE_SOURCE_DIR}/deps/onnxruntime" CACHE PATH "ONNX Runtime")
if (MSVC)
    add_compile_options(/utf-8)
endif()
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_subdirectory("${JUCE_DIR}" juce EXCLUDE_FROM_ALL)

juce_add_plugin(JLRemover
    PRODUCT_NAME "REMOVER VOZ Y COROS PREMIUN - J.L"
    COMPANY_NAME "J.L"
    PLUGIN_MANUFACTURER_CODE Jlau
    PLUGIN_CODE Jlrv
    FORMATS VST3
    VST3_CATEGORIES Fx Tools
    VST3_AUTO_MANIFEST FALSE)

target_sources(JLRemover PRIVATE src/Engine.cpp src/PluginProcessor.cpp src/PluginEditor.cpp)
target_include_directories(JLRemover PRIVATE "${ORT_DIR}/include")
target_compile_definitions(JLRemover PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_USE_MP3AUDIOFORMAT=1 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
target_link_libraries(JLRemover PRIVATE juce::juce_audio_processors juce::juce_audio_formats juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)
if (WIN32)
    target_link_libraries(JLRemover PRIVATE "${ORT_DIR}/lib/onnxruntime.lib" delayimp)
    target_link_options(JLRemover PUBLIC "/DELAYLOAD:onnxruntime.dll")
else()
    target_link_libraries(JLRemover PRIVATE "${ORT_DIR}/lib/libonnxruntime.so")
endif()
