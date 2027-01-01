//<LICENSE>
// Complete reconstructions with ReconFactory and ReconEngine, from projection files to slices: the modules are loaded from
// their libraries as in MuhRec.

#include <nicore_test.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <base/timage.h>
#include <io/io_tiff.h>
#include <ModuleException.h>
#include <ReconConfig.h>
#include <ReconEngine.h>
#include <ReconException.h>
#include <ReconFactory.h>

namespace {
const size_t fileCols = 100UL, fileRows = 30UL;       // the region of interest must end before the last row and column
const size_t cols = 96UL, firstSlice = 4UL, slices = 20UL, projectionCount = 180UL;
const float  resolution = 0.2f;                       // mm/pixel
const double center = 46.3;                           // center of rotation, not in the middle
const double discX = 11.0, discY = -7.0, radius = 20.0; // disc relative to the axis, pixels

/// Attenuation coefficient in 1/cm, different in all rows of the projections
double attenuation(size_t row) { return 0.5+0.1*static_cast<double>(row); }

/// Line integral of the disc, mean over the width of a pixel
double lineIntegral(size_t column, size_t slice, double angle)
{
    const double phi = angle*std::acos(-1.0)/180.0;
    const double position = center+discX*std::cos(phi)+discY*std::sin(phi);
    double chord = 0.0;
    const int steps = 16;
    for (int i=0; i<steps; ++i)
    {
        const double d = static_cast<double>(column)+(i+0.5)/steps-0.5-position;
        chord += std::fabs(d)<radius ? 2.0*std::sqrt(radius*radius-d*d)/steps : 0.0;
    }
    return attenuation(slice)*chord*static_cast<double>(resolution)*0.1;
}

std::unique_ptr<ReconEngine> build(ReconConfig &config)
{
    ReconFactory factory;
    return std::unique_ptr<ReconEngine>(factory.BuildEngine(config,nullptr));
}

/// Builds and runs the engine, returns the message of the exception or an empty string without exception
std::string failure(ReconConfig config)
{
    try
    {
        build(config)->Run3D();
    }
    catch (const std::exception &e) // ReconException, ModuleException, KiplException
    {
        return e.what();
    }
    return "";
}

/// Largest difference of two reconstructions, relative to the attenuation of the slice
double largestDifference(ReconEngine &a, ReconEngine &b)
{
    double result = 0.0;
    for (size_t z=0; z<slices; ++z)
    {
        const auto sliceA = a.GetSlice(z), sliceB = b.GetSlice(z);
        for (size_t i=0; i<sliceA.Size(); ++i)
            result = std::max(result,std::fabs(static_cast<double>(sliceA[i])-static_cast<double>(sliceB[i]))/attenuation(firstSlice+z));
    }
    return result;
}
}

/// Every test has a folder of its own, tests can run at the same time
class ReconEngineTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        std::string name = ::testing::UnitTest::GetInstance()->current_test_info()->name();
        for (auto &c : name)
            c = c=='/' ? '_' : c;
        folder = "tReconEngine_data/"+name+"/";
        std::filesystem::remove_all(folder);
        std::filesystem::create_directories(folder+".imagingtools");
        ReconConfig::setHomePath(folder); // for the log file with the processing times
    }

    void TearDown() override
    {
        if (!HasFailure())
            std::filesystem::remove_all(folder);
    }

    /// The file number i has the angle i-1 degrees
    void writeProjections()
    {
        for (size_t i=0; i<projectionCount; ++i)
        {
            kipl::base::TImage<float,2> img({fileCols,fileRows});
            for (size_t j=0; j<img.Size(); ++j)
                img[j] = static_cast<float>(lineIntegral(j%fileCols,j/fileCols,static_cast<double>(i)));
            write(img,"proj",i+1UL);
        }
    }

    void write(const kipl::base::TImage<float,2> &img, const std::string &name, size_t index)
    {
        char number[8];
        std::snprintf(number,sizeof(number),"%04d",static_cast<int>(index));
        kipl::io::WriteTIFF(img,folder+name+"_"+number+".tif",kipl::base::Float32);
    }

    ReconConfig configuration(const std::string &backProjector)
    {
        ReconConfig config("");
        auto &info = config.ProjectionInfo;
        info.sPath          = folder;
        info.sReferencePath = folder;
        info.sFileMask      = "proj_####.tif";
        info.nFirstIndex    = 1UL;
        info.nLastIndex     = projectionCount;
        info.fScanArc       = {0.0f,179.0f};
        info.fResolution    = {resolution,resolution};
        info.fCenter        = static_cast<float>(center);
        info.roi            = {0UL,firstSlice,cols,firstSlice+slices};
        info.projection_roi = info.roi;
        info.dose_roi       = {0UL,0UL,4UL,slices};
        config.MatrixInfo.bAutomaticSerialize = false;

        config.backprojector.m_sSharedObject = BACKPROJECTOR_LIBRARY;
        config.backprojector.m_sModule       = backProjector;
        BackProjItem item("muhrecbp",BACKPROJECTOR_LIBRARY,backProjector,nullptr);
        config.backprojector.parameters      = item.GetModule()->GetParameters();
        config.backprojector.parameters["SliceBlock"] = "8";
        return config;
    }

    /// Adds a preprocessing module with its default parameters
    void addModule(ReconConfig &config, const std::string &name)
    {
        ModuleConfig module("","Preprocessors");
        module.m_sSharedObject = PREPROCESSING_LIBRARY;
        module.m_sModule       = name;
        ModuleItem item("muhrec",PREPROCESSING_LIBRARY,name,nullptr);
        module.parameters      = item.GetModule()->GetParameters();
        config.modules.push_back(module);
    }

    std::string folder;
};

class ReconEngineTest_Disc : public ReconEngineTest, public ::testing::WithParamInterface<const char *> {};
INSTANTIATE_TEST_SUITE_P(Modules, ReconEngineTest_Disc, ::testing::Values("MultiProjBPparallel","MultiProjBP","NearestNeighborBP"),
    [](const auto &info) { return std::string(info.param); });

// Gray values in 1/cm and position of the disc in all slices, also in the last block, which has fewer slices.
// The axis is in pixel cols/2-1 of the slice, x of the scan is the row.
TEST_P(ReconEngineTest_Disc, testDisc)
{
    writeProjections();
    auto config = configuration(GetParam());
    auto engine = build(config);
    ASSERT_EQ(engine->Run3D(),0);
    EXPECT_TRUE(std::filesystem::exists(folder+".imagingtools/recontiming.json"));
    ASSERT_EQ(engine->GetMatrixDims(),(std::vector<size_t>{cols,cols,slices}));

    const double axis = static_cast<double>(cols/2UL)-1.0, discRow = axis+discX, discColumn = axis+discY;
    // The nearest pixel of the projection is the one below: the disc moves by half a pixel
    const double positionTolerance = std::string(GetParam())=="NearestNeighborBP" ? 0.75 : 0.1;
    double largestInside = 0.0, largestOutside = 0.0, largestShift = 0.0;
    for (size_t z=0; z<slices; ++z)
    {
        const auto slice  = engine->GetSlice(z);
        const double mu   = attenuation(firstSlice+z);
        double inside = 0.0, outside = 0.0, pixels = 0.0, rowSum = 0.0, columnSum = 0.0;
        size_t insideCount = 0UL, outsideCount = 0UL;
        for (size_t i=0; i<slice.Size(); ++i)
        {
            const double row = static_cast<double>(i/cols), column = static_cast<double>(i%cols);
            const double value = static_cast<double>(slice[i])/mu;
            const double distance = std::hypot(row-discRow,column-discColumn);
            if (distance<radius-4.0)
            {
                inside += value;
                ++insideCount;
            }
            if (distance>radius+4.0 && std::hypot(row-axis,column-axis)<40.0)
            {
                outside += std::fabs(value);
                ++outsideCount;
            }
            if (value>0.5)
            {
                pixels    += 1.0;
                rowSum    += row;
                columnSum += column;
            }
        }
        inside  /= static_cast<double>(insideCount);
        outside /= static_cast<double>(outsideCount);
        const std::string label = "slice "+std::to_string(z);
        ASSERT_NEAR(inside,1.0,0.015) << label;
        ASSERT_LT(outside,0.025) << label;
        ASSERT_NEAR(rowSum/pixels,discRow,positionTolerance) << label;
        ASSERT_NEAR(columnSum/pixels,discColumn,positionTolerance) << label;
        ASSERT_NEAR(std::sqrt(pixels/std::acos(-1.0)),radius,0.2) << label;
        largestInside  = std::max(largestInside,std::fabs(inside-1.0));
        largestOutside = std::max(largestOutside,outside);
        largestShift   = std::max({largestShift,std::fabs(rowSum/pixels-discRow),std::fabs(columnSum/pixels-discColumn)});
    }
    std::cout << "[measured] " << GetParam() << ": gray value " << largestInside << ", outside " << largestOutside
              << ", position " << largestShift << " pixels" << std::endl;
}

// Counts with open beam, dark current and a different dose in every projection, normalized by a module of the chain: the
// same slices as from the line integrals
TEST_F(ReconEngineTest, testNormalization)
{
    writeProjections();
    auto config = configuration("MultiProjBPparallel");
    auto direct = build(config);
    ASSERT_EQ(direct->Run3D(),0);

    const double openBeam = 40000.0, dark = 300.0;
    for (size_t i=0; i<projectionCount; ++i)
    {
        const double dose = openBeam*(1.0+0.2*std::sin(static_cast<double>(i)));
        kipl::base::TImage<float,2> img({fileCols,fileRows});
        for (size_t j=0; j<img.Size(); ++j)
            img[j] = static_cast<float>(dark+dose*std::exp(-lineIntegral(j%fileCols,j/fileCols,static_cast<double>(i))));
        write(img,"counts",i+1UL);
    }
    kipl::base::TImage<float,2> reference({fileCols,fileRows});
    for (size_t i=1UL; i<=3UL; ++i)
    {
        reference = static_cast<float>(openBeam+dark);
        write(reference,"ob",i);
        reference = static_cast<float>(dark);
        write(reference,"dc",i);
    }
    config.ProjectionInfo.sFileMask   = "counts_####.tif";
    config.ProjectionInfo.sOBFileMask = "ob_####.tif";
    config.ProjectionInfo.sDCFileMask = "dc_####.tif";
    config.ProjectionInfo.nOBCount    = 3UL;
    config.ProjectionInfo.nDCCount    = 3UL;
    addModule(config,"FullLogNorm");
    auto normalized = build(config);
    ASSERT_EQ(normalized->Run3D(),0);

    const double difference = largestDifference(*direct,*normalized);
    std::cout << "[measured] largest difference " << difference << std::endl;
    ASSERT_LT(difference,1.0e-3);
}

// The size of the blocks does not change the slices, neither does the back-projection of the stored projections
TEST_F(ReconEngineTest, testBlocksAndRerun)
{
    writeProjections();
    auto config = configuration("MultiProjBPparallel");
    auto blocks = build(config);
    ASSERT_EQ(blocks->Run3D(),0);
    config.backprojector.parameters["SliceBlock"] = "64";
    auto single = build(config);
    ASSERT_EQ(single->Run3D(),0);
    ASSERT_EQ(largestDifference(*blocks,*single),0.0);

    ASSERT_EQ(blocks->Run3D(true),0);
    ASSERT_EQ(largestDifference(*blocks,*single),0.0);
}

// Slices written during the reconstruction have the number of their row in the projections and the same values
TEST_F(ReconEngineTest, testSlicesOnDisk)
{
    writeProjections();
    auto config = configuration("MultiProjBPparallel");
    auto memory = build(config);
    ASSERT_EQ(memory->Run3D(),0);

    config.MatrixInfo.bAutomaticSerialize = true;
    config.MatrixInfo.FileType            = kipl::io::TIFFfloat;
    config.MatrixInfo.sDestinationPath    = folder+"slices/";
    config.MatrixInfo.sFileMask           = "slice_####.tif";
    ASSERT_EQ(build(config)->Run3D(),0);

    size_t files = 0UL;
    for (const auto &entry : std::filesystem::directory_iterator(folder+"slices"))
        files += entry.path().extension()==".tif" ? 1UL : 0UL;
    ASSERT_EQ(files,slices);
    for (size_t z=0; z<slices; ++z)
    {
        char name[32];
        std::snprintf(name,sizeof(name),"slices/slice_%04d.tif",static_cast<int>(firstSlice+z));
        kipl::base::TImage<float,2> slice;
        kipl::io::ReadTIFF(slice,folder+name);
        const auto expected = memory->GetSlice(z);
        ASSERT_EQ(slice.Size(),expected.Size()) << name;
        for (size_t i=0; i<slice.Size(); ++i)
            ASSERT_EQ(slice[i],expected[i]) << name << ", pixel " << i;
    }
}

// Wrong input ends with an exception that names the cause
TEST_F(ReconEngineTest, testErrors)
{
    writeProjections();
    const auto good = configuration("MultiProjBPparallel");

    auto config = good;
    config.backprojector.m_sSharedObject = "NoSuchLibrary";
    EXPECT_NE(failure(config).find("NoSuchLibrary"),std::string::npos);

    config = good;
    config.backprojector.m_sModule = "NoSuchBackProjector";
    EXPECT_NE(failure(config).find("NoSuchBackProjector"),std::string::npos);

    config = good;
    addModule(config,"FullLogNorm");
    config.modules.back().m_sSharedObject = "NoSuchLibrary";
    EXPECT_NE(failure(config).find("NoSuchLibrary"),std::string::npos);

    config = good;
    addModule(config,"FullLogNorm");
    config.modules.back().m_sModule = "NoSuchModule";
    EXPECT_NE(failure(config).find("NoSuchModule"),std::string::npos);

    config = good;
    config.ProjectionInfo.roi = {50UL,firstSlice,40UL,firstSlice+slices};
    EXPECT_NE(failure(config).find("ROI x1<x0"),std::string::npos);

    config = good;
    config.ProjectionInfo.sFileMask = "missing_####.tif";
    EXPECT_NE(failure(config).find("missing_0001.tif"),std::string::npos);

    // One projection in the middle of the scan
    std::filesystem::remove(folder+"proj_0090.tif");
    EXPECT_NE(failure(good).find("proj_0090.tif"),std::string::npos);
}
