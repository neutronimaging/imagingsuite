# define minimum cmake version
cmake_minimum_required(VERSION 3.30)

# execute_process(
#   COMMAND git describe --tags --abbrev=0 | cut -d'v' -f 2
#   WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
#   OUTPUT_VARIABLE IMGSUITE_VERSION
#   OUTPUT_STRIP_TRAILING_WHITESPACE
# )

# Release version, for the macOS bundles; also in QtInstaller/config/config.xml and QtInstaller/packages/core/meta/package.xml.
# The programs and the Python wheels take their version from the git tag.
project(imagingsuite VERSION 4.6.0 LANGUAGES CXX)

option(BUILD_GUI "Build Qt GUI applications and unit tests" ON)
# Off by default: the installer steps package every program in the build folder
option(BUILD_GUI_DEMOS "Build the GUI demo programs WidgetTests and ImagingTests (needs BUILD_GUI)" OFF)
# Roadmap #P1: take kipl, ImagingAlgorithms, AdvancedFilters, ImagingQAAlgorithms, ModuleConfig and ReaderConfig from
# the NICoreLib Conan package (conanfile.py option nicorelib, default); OFF builds the frozen copy in core/.
option(IMAGINGSUITE_USE_NICORELIB "Use the NICoreLib package instead of building core/" ON)
# Roadmap #P2: take QtAddons, QtImaging, QtModuleConfigure and ReaderGUI from the NIGUILib Conan package (conanfile.py
# option niguilib, default); OFF builds the frozen copy in GUI/qt. pyproject.toml sets both OFF for the wheels.
option(IMAGINGSUITE_USE_NIGUILIB "Use the NIGUILib package instead of building GUI/qt" ON)
if(IMAGINGSUITE_USE_NIGUILIB AND NOT IMAGINGSUITE_USE_NICORELIB)
  # NIGUILib links the kipl of the NICoreLib package; with core/ a program would load two different kipl
  message(FATAL_ERROR "IMAGINGSUITE_USE_NIGUILIB needs IMAGINGSUITE_USE_NICORELIB; for the in-tree build set both OFF")
endif()

set(CMAKE_FIND_DEBUG_MODE OFF)
# require C++20
if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif(NOT DEFINED CMAKE_CXX_STANDARD)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE
      "Release"
      CACHE
        STRING
        "Choose the type of build, options are: Debug Release RelWithDebInfo MinSizeRel."
        FORCE
  )
endif(NOT CMAKE_BUILD_TYPE)

if(BUILD_GUI AND DEFINED ENV{QTPATH})
  file(TO_CMAKE_PATH "$ENV{QTPATH}/lib/cmake/;${CMAKE_BINARY_DIR}/generators" PREFIX_PATH)
else()
  file(TO_CMAKE_PATH "${CMAKE_BINARY_DIR}/generators" PREFIX_PATH)
endif()
file(TO_CMAKE_PATH "${PROJECT_SOURCE_DIR}/cmake/;${CMAKE_BINARY_DIR}/generators" MODULE_PATH)

# For wheel builds, Conan generators are placed in the source tree by cibuildwheel's before-build
if(SKBUILD AND EXISTS "${PROJECT_SOURCE_DIR}/generators")
  list(APPEND PREFIX_PATH "${PROJECT_SOURCE_DIR}/generators")
  list(APPEND MODULE_PATH "${PROJECT_SOURCE_DIR}/generators")
endif()

# Set environment variables so that CMAKE can find the packages
set(CMAKE_PREFIX_PATH ${CMAKE_PREFIX_PATH} ${PREFIX_PATH})
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${MODULE_PATH})
message("CMAKE_PREFIX_PATH is: ${CMAKE_PREFIX_PATH}")
message("CMAKE_MODULE_PATH is: ${CMAKE_MODULE_PATH}")
message("QTPATH is: $ENV{QTPATH}")
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)
find_package(Python3 COMPONENTS Interpreter Development.Module)

find_package(Armadillo REQUIRED)
find_package(pybind11 REQUIRED)
find_package(libxml2 REQUIRED)
find_package(OpenBLAS REQUIRED)
find_package(TIFF REQUIRED)
find_package(FFTW3 REQUIRED)
find_package(cfitsio REQUIRED)
find_package(ZLIB REQUIRED)
find_package(HDF5 REQUIRED)

if (WIN32)
  find_package(dirent)
endif()

if (WIN32)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/Release)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib/Release)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/Release)
elseif (LINUX)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
elseif (APPLE)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
  include_directories(SYSTEM ${CMAKE_LIBRARY_OUTPUT_DIRECTORY})
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "arm64")
    # sse2neon provides SSE intrinsics on ARM; installed via brew
    find_path(SSE2NEON_INCLUDE_DIR sse2neon/sse2neon.h
      HINTS /opt/homebrew/include /usr/local/include)
    if(SSE2NEON_INCLUDE_DIR)
      include_directories(SYSTEM ${SSE2NEON_INCLUDE_DIR})
    endif()
  endif()
endif()


if("${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}" VERSION_LESS "3.5")
  message(
    FATAL_ERROR
      "Python v3 interpreter must be greater than or equal to 3.5. Found ${Python3_VERSION_MAJOR}.${Python3_VERSION_MINOR}"
  )
endif()

# Get version from git-describe
execute_process(
  COMMAND git describe --tag
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  RESULT_VARIABLE HAVE_GIT_VERSION_INFO
  OUTPUT_VARIABLE GIT_VERSION_INFO
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
)
if(${HAVE_GIT_VERSION_INFO} EQUAL 0)
  message(STATUS "Got version from Git: ${GIT_VERSION_INFO}")
  add_definitions(-DVERSION="${GIT_VERSION_INFO}")
endif()

include(CTest)

execute_process(
  COMMAND git describe --tag
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  RESULT_VARIABLE HAVE_GIT_VERSION_INFO
  OUTPUT_VARIABLE GIT_VERSION_INFO OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(${HAVE_GIT_VERSION_INFO} EQUAL 0)
  message(STATUS "Got version from Git: ${GIT_VERSION_INFO}")
  add_definitions(-DIMGSUITE_VERSION="${GIT_VERSION_INFO}")
endif()

if(WIN32)
add_compile_options(
  /openmp 
  /O2
  )
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fno-omit-frame-pointer")
  add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -Wunused
    -Wshadow
    -Winit-self
    -Wpointer-arith
    -Woverloaded-virtual
    -Wold-style-cast
    -Wcast-qual
    -Wcast-align
  )
  add_compile_options(
    $<$<COMPILE_LANGUAGE:CXX>:-Woverloaded-virtual>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-operator-names>
  )
endif()

set(PYTHONDIR kipl)
set(INCLUDEDIR ${CMAKE_INSTALL_INCLUDEDIR})

set(EXPORT_NAME ${PROJECT_NAME}-targets)

set(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)
SET(CMAKE_SKIP_BUILD_RPATH FALSE)
SET(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)

if(SKBUILD)
  # Wheel builds: all libs installed to same directory
  if(NOT APPLE)
    set(CMAKE_INSTALL_RPATH $ORIGIN)
  else()
    set(CMAKE_INSTALL_RPATH @loader_path)
  endif()
elseif(NOT APPLE)
  set(CMAKE_INSTALL_RPATH $ORIGIN/../lib)
else()
  set(CMAKE_INSTALL_RPATH @loader_path/../Frameworks @loader_path/../../../lib @loader_path/lib @loader_path)
endif()
# turn on testing
enable_testing()

# Core libraries: the NICoreLib package, or the frozen copy in core/ (its unit tests run in NICoreLib's CI)
set(IMAGINGSUITE_CORE_LIBRARIES kipl ImagingAlgorithms AdvancedFilters ImagingQAAlgorithms ModuleConfig ReaderConfig)
if(IMAGINGSUITE_USE_NICORELIB)
  find_package(NICoreLib REQUIRED)
  message(STATUS "Core libraries from the NICoreLib package (${NICoreLib_DIR})")
  # The frameworks and applications link the plain names
  # Their headers are ordinary include directories (-I), as with core/: imported ones would be system directories,
  # searched after every -I directory, so a local header of the same name would win (SpotClean.h)
  foreach(lib IN LISTS IMAGINGSUITE_CORE_LIBRARIES)
    set_target_properties(nicorelib::${lib} PROPERTIES SYSTEM FALSE)
    add_library(${lib} ALIAS nicorelib::${lib})
  endforeach()
  # In-tree, kipl passes the OpenMP flags on to everything that links it; the package does not. Without them the
  # "#pragma omp" loops here (FDKBackProjectors, StdPreprocModules, kipl's header templates) run on one thread.
  find_package(OpenMP)
  if(OpenMP_CXX_FOUND)
    target_link_libraries(nicorelib::kipl INTERFACE OpenMP::OpenMP_CXX)
  endif()
else()
  add_subdirectory(core/kipl/kipl)

  # Core library tests (use Qt6::Test)
  if(BUILD_GUI)
    add_subdirectory(core/kipl/UnitTests/tAlgorithms)
    add_subdirectory(core/kipl/UnitTests/tDirAnalysis)
    add_subdirectory(core/kipl/UnitTests/tLogging)
    add_subdirectory(core/kipl/UnitTests/tSTLVectorOperations)
    add_subdirectory(core/kipl/UnitTests/tkiplfilters)
    add_subdirectory(core/kipl/UnitTests/tFillHole)
    add_subdirectory(core/kipl/UnitTests/tImageOperators)
    add_subdirectory(core/kipl/UnitTests/tIndex2Coord)
    add_subdirectory(core/kipl/UnitTests/tKIPL_IO)
    add_subdirectory(core/kipl/UnitTests/tNoiseImage)
    add_subdirectory(core/kipl/UnitTests/tedgefunction)
    add_subdirectory(core/kipl/UnitTests/tkiplbasetest)
    add_subdirectory(core/kipl/UnitTests/tKIPLTimers)
    add_subdirectory(core/kipl/UnitTests/tKIPLbaseTImage)
    add_subdirectory(core/kipl/UnitTests/tThreadPool)
    add_subdirectory(core/kipl/UnitTests/tKiplMath)
    add_subdirectory(core/kipl/UnitTests/tKIPLMathFunctions)
    add_subdirectory(core/kipl/UnitTests/tLinFit)
    add_subdirectory(core/kipl/UnitTests/tKIPLHistogram)
    add_subdirectory(core/kipl/UnitTests/tSubImage)
  endif()

  add_subdirectory(core/algorithms/ImagingAlgorithms)
  if(BUILD_GUI)
    add_subdirectory(core/algorithms/UnitTests/tImagingAlgorithms/)
    add_subdirectory(core/algorithms/UnitTests/tSpotCleaners/)
  endif()

  add_subdirectory(core/algorithms/AdvancedFilters)
  # add_subdirectory(core/algorithms/UnitTests/tKiplAdvFilters) # development stuff
  # add_subdirectory(core/algorithms/UnitTests/tAdvancedFilters) # development stuff

  add_subdirectory(core/algorithms/ImagingQAAlgorithms)
  if(BUILD_GUI)
    add_subdirectory(core/algorithms/UnitTests/tImagingQAAlgorithms)
  endif()

  add_subdirectory(core/modules/ModuleConfig)
  if(BUILD_GUI)
    add_subdirectory(core/modules/UnitTests/tModuleConfig)
  endif()

  add_subdirectory(core/modules/ReaderConfig)
  if(BUILD_GUI)
    add_subdirectory(core/modules/UnitTests/tReaderConfig)
  endif()

  # Consumers get the include directories from the targets, as with the package
  target_include_directories(kipl INTERFACE ${PROJECT_SOURCE_DIR}/core/kipl/kipl/include)
  target_include_directories(ImagingAlgorithms INTERFACE ${PROJECT_SOURCE_DIR}/core/algorithms/ImagingAlgorithms/include)
  target_include_directories(AdvancedFilters INTERFACE ${PROJECT_SOURCE_DIR}/core/algorithms/AdvancedFilters)
  target_include_directories(ImagingQAAlgorithms INTERFACE ${PROJECT_SOURCE_DIR}/core/algorithms/ImagingQAAlgorithms)
  target_include_directories(ModuleConfig INTERFACE ${PROJECT_SOURCE_DIR}/core/modules/ModuleConfig/include)
  target_include_directories(ReaderConfig INTERFACE ${PROJECT_SOURCE_DIR}/core/modules/ReaderConfig)
endif()

# Qt GUI libraries: the NIGUILib package, or the frozen copy in GUI/qt (its unit test runs in NIGUILib's CI)
set(IMAGINGSUITE_GUI_LIBRARIES QtAddons QtImaging QtModuleConfigure ReaderGUI)
if(BUILD_GUI AND IMAGINGSUITE_USE_NIGUILIB)
  find_package(NIGUILib REQUIRED) # also checks the Qt version
  message(STATUS "GUI libraries from the NIGUILib package (${NIGUILib_DIR})")
  # Plain names and -I include directories, as for the core libraries above
  foreach(lib IN LISTS IMAGINGSUITE_GUI_LIBRARIES)
    set_target_properties(niguilib::${lib} PROPERTIES SYSTEM FALSE)
    add_library(${lib} ALIAS niguilib::${lib})
  endforeach()
  if(BUILD_GUI_DEMOS)
    message(WARNING "BUILD_GUI_DEMOS is ignored with the NIGUILib package: the demo programs are in NIGUILib")
  endif()
elseif(BUILD_GUI)
  foreach(lib IN LISTS IMAGINGSUITE_GUI_LIBRARIES)
    add_subdirectory(GUI/qt/${lib})
    # Consumers get the include directories from the targets, as with the package
    target_include_directories(${lib} INTERFACE ${PROJECT_SOURCE_DIR}/GUI/qt/${lib})
  endforeach()
  add_subdirectory(GUI/qt/UnitTests/testQtAddons) # Qt Test
  if(BUILD_GUI_DEMOS)
    add_subdirectory(GUI/qt/WidgetTests)
    add_subdirectory(GUI/qt/ImagingTests)
  endif()
endif()

# Tomography
add_subdirectory(frameworks/tomography/Framework/ReconFramework)
add_subdirectory(frameworks/tomography/Framework/ReconAlgorithms/ReconAlgorithms)
add_subdirectory(frameworks/tomography/Backprojectors/StdBackProjectors)
add_subdirectory(frameworks/tomography/Backprojectors/FDKBackProjectors)
add_subdirectory(frameworks/tomography/Preprocessing/StdPreprocModules)
add_subdirectory(frameworks/tomography/Preprocessing/InspectorModules)

if(BUILD_GUI)
  add_subdirectory(frameworks/tomography/UnitTests/tReconConfig)
  if (NOT WIN32)
    add_subdirectory(frameworks/tomography/UnitTests/tFrameWork)
  endif()
  add_subdirectory(frameworks/tomography/UnitTests/tBBLogNorm)
  add_subdirectory(frameworks/tomography/UnitTests/tFDKBackProjectors)
  add_subdirectory(frameworks/tomography/UnitTests/tStdPreprocModules)
  # add_subdirectory(frameworks/tomography/UnitTests/tIterativeBackProj) # Not relevant
  add_subdirectory(frameworks/tomography/UnitTests/tReconAlgorithms)
  add_subdirectory(frameworks/tomography/UnitTests/tStdBackProjectors)

  # Tomography GUI
  add_subdirectory(frameworks/tomography/Preprocessing/InspectorModulesGUI)
  add_subdirectory(frameworks/tomography/Preprocessing/StdPreprocModulesGUI)

  # applications
  add_subdirectory(applications/muhrec)
  if (WIN32)
     add_subdirectory(applications/CLI/muhrecCLI)
  #   add_subdirectory(applications/verticalslicer)
  #   add_subdirectory(applications/CLI/multiframesplitter)
  endif()
  add_subdirectory(applications/CLI/multiframesplitter)
  add_subdirectory(applications/CLI/verticalslicer)

  add_subdirectory(applications/imageviewer)
endif()

# Binder modules
add_subdirectory(frameworks/tomography/pyMuhRec)
add_subdirectory(package/bindings/pyimgalg)
add_subdirectory(package/bindings/pyadvancedfilters)

