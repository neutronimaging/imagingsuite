nicore_add_gtest(tBBLogNorm tst_BBLogNorm.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework)
target_include_directories(tBBLogNorm PRIVATE
  ../../Framework/ReconFramework/include/
)
