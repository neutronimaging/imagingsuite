# Unit tests for the tomography framework

GoogleTest programs without Qt, built with MuhRec (`testsupport/CMakeLists.txt`: `nicore_add_gtest`). gtest comes from Conan
and is linked statically into the test programs only. In the build folder:

```bash
ctest -j 8                                              # all tests, each in its own process
./tReconConfig --gtest_filter='ReconConfigTests.testC*' # some tests of one program
```

- `NICORE_COMPARE(actual, expected)` compares floating point numbers with the tolerance of Qt Test's `QCOMPARE`
  (`testsupport/nicore_test.h`, a copy of the file in NICoreLib).
- Tests with a table of settings are `TEST_P`; every setting is a test with its own name.
- With `ctest -j` tests run at the same time in the same folder: two tests must not write the same file.
- `tIterativeBackProj` (still Qt Test) and `tReconFramework` are not built.

## tBBLogNorm
- Test skeleton implemented
- No tests provided
- To be implemented during reengineering of the module.

## tReconConfig
- Tests for the CLI arguments are implemented
- Default constructor, Copy constructor and assignment
- Configuration file: all settings, empty texts, special characters and numbers written and read back, wrong files

## tReconEngine
- Complete reconstructions with `ReconFactory` and `ReconEngine` from projection files, modules loaded from their libraries
- Gray values, position and background of a disc for the three back-projectors; open beam, dark current and dose with
  `FullLogNorm`; size of the slice blocks; slices on disk; error messages for wrong input

## tFramework
