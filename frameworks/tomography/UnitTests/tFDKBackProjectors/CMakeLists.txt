nicore_add_gtest(tFDKBackProjectors tst_FDKBackprojectors.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework FDKBackProjectors)
target_include_directories(tFDKBackProjectors PRIVATE
  ../../Framework/ReconFramework/include/
  ../../Backprojectors/FDKBackProjectors/src/
)
