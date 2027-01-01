nicore_add_gtest(tReconConfig tst_ReconConfig.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework)
target_include_directories(tReconConfig PRIVATE
  ../../Framework/ReconFramework/include/
)
