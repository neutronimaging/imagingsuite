nicore_add_gtest(tReconAlgorithms tst_algorithmtester.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework ReconAlgorithms)
target_include_directories(tReconAlgorithms PRIVATE
  ../../Framework/ReconFramework/include/
  ../../Framework/ReconAlgorithms/ReconAlgorithms/
)
