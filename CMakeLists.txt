cmake_minimum_required(VERSION 3.22)

project(WorkestraTeclas VERSION 0.2.0 LANGUAGES CXX)

# macOS remains the first production target. Windows is supported for development.
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.7" CACHE STRING "Minimum supported macOS version" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "Initial macOS architecture" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# Pin JUCE for reproducible builds. Update deliberately after compatibility testing.
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE)

juce_add_gui_app(WorkestraTeclas
    PRODUCT_NAME "Workestra Teclas"
    COMPANY_NAME "Workestra"
    BUNDLE_ID "app.workestra.teclas"
)

juce_generate_juce_header(WorkestraTeclas)

target_sources(WorkestraTeclas
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/MainComponent.h
        Source/Audio/AudioEngine.cpp
        Source/Audio/AudioEngine.h
        Source/Audio/Layer.cpp
        Source/Audio/Layer.h
        Source/Audio/MidiEventQueue.h
        Source/Audio/SampleData.cpp
        Source/Audio/SampleData.h
        Source/Audio/Voice.h
        Source/UI/LayerStrip.cpp
        Source/UI/LayerStrip.h
)

target_compile_definitions(WorkestraTeclas
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_PLUGINHOST_VST3=1
        JUCE_PLUGINHOST_AU=0
)

target_link_libraries(WorkestraTeclas
    PRIVATE
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(APPLE)
    set_target_properties(WorkestraTeclas PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_GUI_IDENTIFIER "app.workestra.teclas"
        MACOSX_BUNDLE_BUNDLE_NAME "Workestra Teclas"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_LONG_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

if(WIN32)
    set_target_properties(WorkestraTeclas PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    )
endif()
