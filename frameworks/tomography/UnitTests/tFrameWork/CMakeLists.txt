nicore_add_gtest(tFramework tst_frameworktest.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework)
target_include_directories(tFramework PRIVATE
  ../../Framework/ReconFramework/include/
)
