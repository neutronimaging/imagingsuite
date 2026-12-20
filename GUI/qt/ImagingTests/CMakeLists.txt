
set(TARGET_NAME "ImagingTests")
project(${TARGET_NAME} VERSION 0.1 LANGUAGES CXX)

# Demo program for QtImaging and QtAddons (not a unit test; not installed)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 COMPONENTS Widgets Charts PrintSupport REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets Charts PrintSupport)

include_directories(
    ../QtAddons
    ../QtImaging
    )

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    )

qt_add_executable(${TARGET_NAME} MANUAL_FINALIZATION ${PROJECT_SOURCES})

target_link_libraries(${TARGET_NAME} PRIVATE
    Qt6::Core
    Qt6::Widgets
    kipl
    ReaderConfig
    QtAddons
    QtImaging
    )

set_target_properties(${TARGET_NAME} PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER imagingtests.psi.ch
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    )

qt_finalize_executable(${TARGET_NAME})
