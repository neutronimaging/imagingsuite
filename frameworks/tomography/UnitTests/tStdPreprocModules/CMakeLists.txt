

set(TARGET_NAME "tStdPreprocModules")
project(${TARGET_NAME} LANGUAGES CXX)

enable_testing()

find_package(QT NAMES Qt6 COMPONENTS Test REQUIRED)
find_package(Qt6 COMPONENTS Test REQUIRED)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)


set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(
    ../../Framework/ReconFramework/include/
    ../../Preprocessing/StdPreprocModules/include
)

set(SRC_FILES
    tst_StdPreprocModules.cpp)

add_executable(${TARGET_NAME} ${SRC_FILES})

# StdPreprocModules/include has SpotClean.h and ProjectionFilter.h like ImagingAlgorithms; <SpotClean.h> means the
# ImagingAlgorithms header, so its directory comes first (it did when the include paths were listed here)
target_include_directories(${TARGET_NAME} BEFORE PRIVATE
  $<TARGET_PROPERTY:ImagingAlgorithms,INTERFACE_INCLUDE_DIRECTORIES>
)

target_link_libraries(${TARGET_NAME}
    PUBLIC
        Qt6::Test
        kipl
        ModuleConfig
        ImagingAlgorithms
        ReconFramework
        StdPreprocModules
    )

add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
