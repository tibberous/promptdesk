cmake_minimum_required(VERSION 3.21)
project(PromptGen VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6 — point CMAKE_PREFIX_PATH at the Qt install if not on the default path,
# e.g. -DCMAKE_PREFIX_PATH=C:/Qt/6.6.3/msvc2019_64
find_package(Qt6 REQUIRED COMPONENTS Widgets Svg)

set(PROMPT_SOURCES
    src/main.cpp
    src/DebugLog.cpp
    src/Localization.cpp
    src/PromptData.cpp
    src/Panes.cpp
    src/Theme.cpp
    src/MainWindow.cpp
    src/FileOps.cpp
    src/PhaseProcess.cpp
    src/Lifecycle.cpp
    src/SoundManager.cpp
)

set(PROMPT_HEADERS
    src/DebugLog.h
    src/Localization.h
    src/PromptData.h
    src/Panes.h
    src/Theme.h
    src/MainWindow.h
    src/FileOps.h
    src/PhaseProcess.h
    src/Lifecycle.h
    src/SoundManager.h
)

# Embed the application icon on Windows via an .rc file.
if(WIN32 AND EXISTS "${CMAKE_SOURCE_DIR}/app.rc")
    list(APPEND PROMPT_SOURCES app.rc)
endif()

qt_standard_project_setup()

qt_add_executable(PromptGen WIN32 ${PROMPT_SOURCES} ${PROMPT_HEADERS})

target_link_libraries(PromptGen PRIVATE Qt6::Widgets Qt6::Svg)

# Win32 multimedia (PlaySound) for SoundManager — part of the Windows SDK.
if(WIN32)
    target_link_libraries(PromptGen PRIVATE winmm)
endif()

# Copy the icon next to the exe so QApplication::setWindowIcon finds it at runtime.
if(EXISTS "${CMAKE_SOURCE_DIR}/icon.ico")
    add_custom_command(TARGET PromptGen POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/icon.ico" "$<TARGET_FILE_DIR:PromptGen>/icon.ico")
endif()
