// add necessary includes here
#include <nicore_test.h>

#include <iostream>
#include <string>
#include <map>
#include <exception>

#include <fdkbackproj.h>
#include <fdkbp.h>
#include <fdkbp_single.h>

TEST(TFDKBackProjectors, test_GetModuleList)
{
    std::map<std::string, std::map<std::string, std::string> > modulelist;
    GetModuleList("muhrecbp", reinterpret_cast<void *>(&modulelist));
    std::cout << modulelist.size() << std::endl;

    NICORE_COMPARE(modulelist.size(), 2UL);
}

TEST(TFDKBackProjectors, test_ftkbp_Initialize)
{

}

TEST(TFDKBackProjectors, test_ftkbp_single_Initialize)
{

}

TEST(TFDKBackProjectors, test_enum_algorithm)
{
    eFDKbp_singleAlgorithms alg;
    string2enum("c", alg);
    NICORE_COMPARE(alg, eFDKbp_singleAlgorithms::c);

    string2enum("c2", alg);
    NICORE_COMPARE(alg, eFDKbp_singleAlgorithms::c2);

    string2enum("stl", alg);
    NICORE_COMPARE(alg, eFDKbp_singleAlgorithms::stl);

    string2enum("reference", alg);
    NICORE_COMPARE(alg, eFDKbp_singleAlgorithms::reference);

    NICORE_COMPARE(enum2string(eFDKbp_singleAlgorithms::reference), "reference");
    NICORE_COMPARE(enum2string(eFDKbp_singleAlgorithms::c), "c");
    NICORE_COMPARE(enum2string(eFDKbp_singleAlgorithms::c2), "c2");
    NICORE_COMPARE(enum2string(eFDKbp_singleAlgorithms::stl), "stl");

    ASSERT_THROW(string2enum("unknown", alg), std::runtime_error);
    ASSERT_THROW(enum2string(static_cast<eFDKbp_singleAlgorithms>(-1)), std::runtime_error);
}

TEST(TFDKBackProjectors, test_enum_interpolation)
{
    eFDKbp_interpolation interp;
    string2enum("nearest", interp);
    NICORE_COMPARE(interp, eFDKbp_interpolation::nearest);

    string2enum("bilinear", interp);
    NICORE_COMPARE(interp, eFDKbp_interpolation::bilinear);

    NICORE_COMPARE(enum2string(eFDKbp_interpolation::nearest), "nearest");
    NICORE_COMPARE(enum2string(eFDKbp_interpolation::bilinear), "bilinear");

    ASSERT_THROW(string2enum("unknown", interp), std::runtime_error);
    ASSERT_THROW(enum2string(static_cast<eFDKbp_interpolation>(-1)), std::runtime_error);

}
