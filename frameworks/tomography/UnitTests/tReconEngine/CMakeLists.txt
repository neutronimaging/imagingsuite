nicore_add_gtest(tReconEngine tst_reconengine.cpp
  LIBRARIES kipl ModuleConfig ImagingAlgorithms ReconFramework)
target_include_directories(tReconEngine PRIVATE
  ../../Framework/ReconFramework/include/
)
# The engine loads the modules at run time
add_dependencies(tReconEngine StdBackProjectors StdPreprocModules)
target_compile_definitions(tReconEngine PRIVATE
  BACKPROJECTOR_LIBRARY="$<TARGET_FILE:StdBackProjectors>"
  PREPROCESSING_LIBRARY="$<TARGET_FILE:StdPreprocModules>"
)
