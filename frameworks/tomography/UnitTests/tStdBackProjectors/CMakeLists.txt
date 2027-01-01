nicore_add_gtest(tStdBackProjectors tst_StdBackProjectors.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework StdBackProjectors)
target_include_directories(tStdBackProjectors PRIVATE
  ../../Framework/ReconFramework/include/
  ../../Backprojectors/StdBackProjectors/include
)
