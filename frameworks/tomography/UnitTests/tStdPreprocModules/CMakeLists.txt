nicore_add_gtest(tStdPreprocModules tst_StdPreprocModules.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework StdPreprocModules)
target_include_directories(tStdPreprocModules PRIVATE
  ../../Framework/ReconFramework/include/
  ../../Preprocessing/StdPreprocModules/include
)

# StdPreprocModules/include has SpotClean.h and ProjectionFilter.h like ImagingAlgorithms; <SpotClean.h> means the
# ImagingAlgorithms header, so its directory comes first (it did when the include paths were listed here)
target_include_directories(tStdPreprocModules BEFORE PRIVATE
  $<TARGET_PROPERTY:ImagingAlgorithms,INTERFACE_INCLUDE_DIRECTORIES>
)
