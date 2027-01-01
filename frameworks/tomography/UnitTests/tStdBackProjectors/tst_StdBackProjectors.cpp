#include <nicore_test.h>

#include <iostream>
#include <cmath>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// add necessary includes here
#include <StdBackProjectors.h>
#include <MultiProjBP.h>
#include <MultiProjBPparallel.h>
#include <NNMultiProjBP.h>
#include <tomocenter.h>

TEST(TStdBackProjectors, test_GetModuleList)
{
    std::map<std::string, std::map<std::string, std::string> > modulelist;
    GetModuleList("muhrecbp", reinterpret_cast<void *>(&modulelist));
    std::cout << modulelist.size() << std::endl;

    NICORE_COMPARE(modulelist.size(), 3UL);
}

TEST(TStdBackProjectors, test_MultiProjBP_Initialize)
{
    MultiProjectionBP bp;

}

TEST(TStdBackProjectors, test_MultiProjBPparallel_Initialize)
{

}

TEST(TStdBackProjectors, test_NNMultiProjBP_Initialize)
{

}

namespace {
struct AllProjectionsUsedCase
{
    const char * name;
    size_t bufferSize;
    size_t count;
};
std::ostream & operator<<(std::ostream &s, const AllProjectionsUsedCase &c) { return s << c.name; }
}

class TStdBackProjectors_test_AllProjectionsUsed : public ::testing::TestWithParam<AllProjectionsUsedCase> {};
INSTANTIATE_TEST_SUITE_P(Settings, TStdBackProjectors_test_AllProjectionsUsed, ::testing::Values(
    AllProjectionsUsedCase{"one_full_buffer", size_t(16), size_t(16)},
    AllProjectionsUsedCase{"full_buffer_and_one_projection", size_t(16), size_t(17)},
    AllProjectionsUsedCase{"two_full_buffers_and_a_part", size_t(16), size_t(40)},
    AllProjectionsUsedCase{"buffer_for_one_projection", size_t(1), size_t(3)},
    AllProjectionsUsedCase{"buffer_29_full", size_t(29), size_t(29)},
    AllProjectionsUsedCase{"buffer_29_100_projections", size_t(29), size_t(100)},
    AllProjectionsUsedCase{"buffer_64_full", size_t(64), size_t(64)},
    AllProjectionsUsedCase{"buffer_64_100_projections", size_t(64), size_t(100)}),
    [](const auto &info) { return std::string(info.param.name); });

// Projection i has the value i+1 in all pixels: without filter the centre is the sum of these values.
TEST_P(TStdBackProjectors_test_AllProjectionsUsed, test_AllProjectionsUsed)
{
    const size_t bufferSize = GetParam().bufferSize;
    const size_t count = GetParam().count;
    const size_t cols = 32UL, slices = 8UL;

    ReconConfig config("");
    config.ProjectionInfo.nDims         = {cols,slices};
    config.ProjectionInfo.fCenter       = 0.5f*static_cast<float>(cols);
    config.ProjectionInfo.bCorrectTilt  = false;
    config.MatrixInfo.bUseROI           = false;

    kipl::base::TImage<float,3> projections({cols,slices,count});
    std::ostringstream weights, angles;
    float expected = 0.0f;
    for (size_t i=0; i<count; ++i)
    {
        const float value = static_cast<float>(i+1UL);
        std::fill_n(projections.GetLinePtr(0,i),cols*slices,value);
        expected += value;
        weights  << "1 ";
        angles   << 360.0*static_cast<double>(i)/static_cast<double>(count) << " ";
    }
    std::map<std::string,std::string> projectionParameters = {{"weights",weights.str()},{"angles",angles.str()}};

    std::vector<std::unique_ptr<StdBackProjectorBase>> backProjectors;
    backProjectors.push_back(std::make_unique<MultiProjectionBP>());
    backProjectors.push_back(std::make_unique<MultiProjectionBPparallel>());
    backProjectors.push_back(std::make_unique<NearestNeighborBP>());
    for (auto & bp : backProjectors)
    {
        auto parameters = bp->GetParameters();
        parameters["filtertype"]           = "none";
        parameters["ProjectionBufferSize"] = std::to_string(bufferSize);
        bp->Configure(config,parameters);
        bp->SetROI({0UL,0UL,cols,slices});
        bp->Process(projections,projectionParameters);

        const float value = bp->GetSlice(slices/2UL)[cols/2UL*cols+cols/2UL];
        ASSERT_TRUE(std::fabs(value-expected)<=1.0e-4f*expected) << (bp->Name()+": "+std::to_string(value)+", expected "+std::to_string(expected));
    }
}

namespace {
struct MultiProjBPparallel_ProcessCase
{
    const char * name;
    bool circularMask;
    int threads;
};
std::ostream & operator<<(std::ostream &s, const MultiProjBPparallel_ProcessCase &c) { return s << c.name; }
}

class TStdBackProjectors_test_MultiProjBPparallel_Process : public ::testing::TestWithParam<MultiProjBPparallel_ProcessCase> {};
INSTANTIATE_TEST_SUITE_P(Settings, TStdBackProjectors_test_MultiProjBPparallel_Process, ::testing::Values(
    MultiProjBPparallel_ProcessCase{"circular_mask_1_thread", true, 1},
    MultiProjBPparallel_ProcessCase{"circular_mask_3_threads", true, 3},
    MultiProjBPparallel_ProcessCase{"no_mask_1_thread", false, 1},
    MultiProjBPparallel_ProcessCase{"no_mask_3_threads", false, 3}),
    [](const auto &info) { return std::string(info.param.name); });

// The version with threads gives the same slices as the one without, in all rows
TEST_P(TStdBackProjectors_test_MultiProjBPparallel_Process, test_MultiProjBPparallel_Process)
{
    const bool circularMask = GetParam().circularMask;
    const int threads = GetParam().threads;
    const size_t cols = 64UL, slices = 16UL, count = 20UL;

    ReconConfig config("");
    config.System.nMaxThreads           = threads;
    config.ProjectionInfo.nDims         = {cols,slices};
    config.ProjectionInfo.fCenter       = 0.5f*static_cast<float>(cols);
    config.ProjectionInfo.bCorrectTilt  = false;
    config.MatrixInfo.bUseROI           = false;

    kipl::base::TImage<float,3> projections({cols,slices,count});
    for (size_t i=0; i<projections.Size(); ++i)
        projections[i] = 1.0f+static_cast<float>((i*7919UL)%1009UL)/1009.0f;

    std::ostringstream weights, angles;
    for (size_t i=0; i<count; ++i)
    {
        weights << "1 ";
        angles  << 18UL*i << " ";
    }
    std::map<std::string,std::string> projectionParameters = {{"weights",weights.str()},{"angles",angles.str()}};

    MultiProjectionBP         serial;
    MultiProjectionBPparallel parallel;
    for (StdBackProjectorBase * bp : {static_cast<StdBackProjectorBase *>(&serial),static_cast<StdBackProjectorBase *>(&parallel)})
    {
        auto parameters = bp->GetParameters();
        parameters["usecircularmask"] = circularMask ? "true" : "false";
        parameters["filtertype"]      = "none";
        bp->Configure(config,parameters);
        bp->SetROI({0UL,0UL,cols,slices});
        bp->Process(projections,projectionParameters);
    }

    for (size_t z=0; z<slices; ++z)
    {
        const auto expected = serial.GetSlice(z);
        const auto actual   = parallel.GetSlice(z);
        NICORE_COMPARE(actual.Size(), expected.Size());
        ASSERT_TRUE(expected[cols/2UL*cols+cols/2UL]>0.0f);
        for (size_t i=0; i<expected.Size(); ++i)
            ASSERT_TRUE(actual[i]==expected[i]) << ("slice "+std::to_string(z)+", row "+std::to_string(i/cols)+", column "+std::to_string(i%cols));
    }
}

namespace {
const size_t tiltCols = 64UL, tiltSlices = 96UL;

ReconConfig tiltConfig(bool correct, float angle, float pivot, int threads = 3)
{
    ReconConfig config("");
    config.System.nMaxThreads                = threads;
    config.ProjectionInfo.nDims              = {tiltCols,tiltSlices};
    config.ProjectionInfo.fCenter            = 0.5f*static_cast<float>(tiltCols);
    config.ProjectionInfo.bCorrectTilt       = correct;
    config.ProjectionInfo.fTiltAngle         = angle;
    config.ProjectionInfo.fTiltPivotPosition = pivot;
    config.MatrixInfo.bUseROI                = false;
    return config;
}

std::vector<std::unique_ptr<StdBackProjectorBase>> allBackProjectors()
{
    std::vector<std::unique_ptr<StdBackProjectorBase>> bp;
    bp.push_back(std::make_unique<MultiProjectionBP>());
    bp.push_back(std::make_unique<MultiProjectionBPparallel>());
    bp.push_back(std::make_unique<NearestNeighborBP>());
    return bp;
}

// Back-projects the slices first to last-1 without filter and mask, count projections over 360 degrees
void backProject(StdBackProjectorBase &bp, const ReconConfig &config, const kipl::base::TImage<float,3> &projections,
                 size_t first, size_t last, size_t bufferSize = 16UL)
{
    const size_t cols = projections.Size(0), count = projections.Size(2);
    auto parameters = bp.GetParameters();
    parameters["usecircularmask"]      = "false";
    parameters["filtertype"]           = "none";
    parameters["ProjectionBufferSize"] = std::to_string(bufferSize);
    bp.Configure(config,parameters);
    bp.SetROI({0UL,first,cols,last});

    kipl::base::TImage<float,3> block({cols,last-first,count});
    std::ostringstream weights, angles;
    for (size_t i=0; i<count; ++i)
    {
        std::copy_n(projections.GetLinePtr(first,i),block.Size(0)*block.Size(1),block.GetLinePtr(0,i));
        weights << "1 ";
        angles  << 360.0*static_cast<double>(i)/static_cast<double>(count) << " ";
    }
    bp.Process(block,{{"weights",weights.str()},{"angles",angles.str()}});
}

kipl::base::TImage<float,3> tiltTestProjections(size_t count)
{
    kipl::base::TImage<float,3> projections({tiltCols,tiltSlices,count});
    for (size_t i=0; i<projections.Size(); ++i)
        projections[i] = 1.0f+static_cast<float>((i*7919UL)%1009UL)/1009.0f;
    return projections;
}
}

// A buffer for more than 1024 projections gives the same result as a small one
TEST(TStdBackProjectors, test_LargeProjectionBuffer)
{
    const size_t cols = 32UL, slices = 8UL, count = 1100UL;
    kipl::base::TImage<float,3> projections({cols,slices,count});
    for (size_t i=0; i<projections.Size(); ++i)
        projections[i] = 1.0f+static_cast<float>((i*7919UL)%1009UL)/1009.0f;

    ReconConfig config("");
    config.ProjectionInfo.nDims        = {cols,slices};
    config.ProjectionInfo.fCenter      = 0.5f*static_cast<float>(cols);
    config.ProjectionInfo.bCorrectTilt = false;
    config.MatrixInfo.bUseROI          = false;

    auto small = allBackProjectors(), large = allBackProjectors();
    for (size_t k=0; k<small.size(); ++k)
    {
        backProject(*small[k],config,projections,0UL,slices,16UL);
        backProject(*large[k],config,projections,0UL,slices,count);
        for (size_t z=0; z<slices; ++z)
        {
            const auto expected = small[k]->GetSlice(z), actual = large[k]->GetSlice(z);
            ASSERT_TRUE(expected[cols/2UL*cols+cols/2UL]>0.0f);
            for (size_t i=0; i<expected.Size(); ++i)
                ASSERT_TRUE(actual[i]==expected[i]) << (large[k]->Name()+", slice "+std::to_string(z)+", pixel "+std::to_string(i));
        }
    }
}

// A block with more than 8192 slices gives the same result as smaller blocks
TEST(TStdBackProjectors, test_LargeSliceBlock)
{
    const size_t cols = 16UL, slices = 8300UL, count = 5UL;
    kipl::base::TImage<float,3> projections({cols,slices,count});
    for (size_t i=0; i<projections.Size(); ++i)
        projections[i] = 1.0f+static_cast<float>((i*7919UL)%1009UL)/1009.0f;

    ReconConfig config("");
    config.ProjectionInfo.nDims        = {cols,slices};
    config.ProjectionInfo.fCenter      = 0.5f*static_cast<float>(cols);
    config.ProjectionInfo.bCorrectTilt = false;
    config.MatrixInfo.bUseROI          = false;

    auto large = allBackProjectors(), small = allBackProjectors();
    const std::vector<size_t> blocks = {0UL,4096UL,slices};
    for (size_t k=0; k<large.size(); ++k)
    {
        backProject(*large[k],config,projections,0UL,slices);
        for (size_t block=1; block<blocks.size(); ++block)
        {
            const size_t first = blocks[block-1];
            backProject(*small[k],config,projections,first,blocks[block]);
            for (size_t z=first; z<blocks[block]; ++z)
            {
                const auto expected = small[k]->GetSlice(z-first), actual = large[k]->GetSlice(z);
                ASSERT_TRUE(expected[cols/2UL*cols+cols/2UL]>0.0f);
                for (size_t i=0; i<expected.Size(); ++i)
                    ASSERT_TRUE(actual[i]==expected[i]) << (large[k]->Name()+", slice "+std::to_string(z)+", pixel "+std::to_string(i));
            }
        }
    }
}

// The slices do not depend on the number of slices in the block. The last slices beyond a multiple of 4 are not computed.
TEST(TStdBackProjectors, test_AnyNumberOfSlices)
{
    const size_t cols = 32UL, slices = 36UL, count = 20UL;
    kipl::base::TImage<float,3> projections({cols,slices,count});
    for (size_t i=0; i<projections.Size(); ++i)
        projections[i] = 1.0f+static_cast<float>((i*7919UL)%1009UL)/1009.0f;

    ReconConfig config("");
    config.ProjectionInfo.nDims        = {cols,slices};
    config.ProjectionInfo.fCenter      = 0.5f*static_cast<float>(cols);
    config.ProjectionInfo.bCorrectTilt = false;
    config.MatrixInfo.bUseROI          = false;

    for (auto & bp : allBackProjectors())
    {
        backProject(*bp,config,projections,0UL,slices);
        std::vector<kipl::base::TImage<float,2>> expected;
        for (size_t z=0; z<slices; ++z)
            expected.push_back(bp->GetSlice(z));

        for (size_t n : {5UL,9UL,10UL,11UL,33UL})
        {
            backProject(*bp,config,projections,0UL,n);
            for (size_t z=0; z<n/4UL*4UL; ++z)
            {
                const auto actual = bp->GetSlice(z);
                ASSERT_TRUE(expected[z][cols/2UL*cols+cols/2UL]>0.0f);
                for (size_t i=0; i<actual.Size(); ++i)
                    ASSERT_TRUE(actual[i]==expected[z][i]) << (bp->Name()+", "+std::to_string(n)+" slices, slice "+std::to_string(z)
                                                        +", pixel "+std::to_string(i));
            }
        }
    }
}

namespace {
struct TiltCorrectionCase
{
    const char * name;
    float angle;
    float pivot;
    size_t first;
};
std::ostream & operator<<(std::ostream &s, const TiltCorrectionCase &c) { return s << c.name; }
}

class TStdBackProjectors_test_TiltCorrection : public ::testing::TestWithParam<TiltCorrectionCase> {};
INSTANTIATE_TEST_SUITE_P(Settings, TStdBackProjectors_test_TiltCorrection, ::testing::Values(
    TiltCorrectionCase{"1_degree", 1.0f, 48.0f, size_t(0)},
    TiltCorrectionCase{"5_degrees_first_row_as_pivot", 5.0f, 0.0f, size_t(0)},
    TiltCorrectionCase{"minus_5_degrees_pivot_outside", -5.0f, 120.0f, size_t(0)},
    TiltCorrectionCase{"minus_5_degrees_block_from_slice_40", -5.0f, 48.0f, size_t(40)}),
    [](const auto &info) { return std::string(info.param.name); });

// The gray value of the projection is the column, i.e. the back-projected value is the position on the detector.
TEST_P(TStdBackProjectors_test_TiltCorrection, test_TiltCorrection)
{
    const float angle = GetParam().angle;
    const float pivot = GetParam().pivot;
    const size_t first = GetParam().first;

    kipl::base::TImage<float,3> projection({tiltCols,tiltSlices,1UL});
    for (size_t i=0; i<projection.Size(); ++i)
        projection[i] = static_cast<float>(i%tiltCols);

    for (auto & bp : allBackProjectors())
    {
        const bool nearest = dynamic_cast<NearestNeighborBP *>(bp.get())!=nullptr;
        backProject(*bp,tiltConfig(true,angle,pivot),projection,first,tiltSlices);

        for (size_t z=first; z<tiltSlices; ++z)
        {
            const auto slice = bp->GetSlice(z-first);
            const double axis = 0.5*static_cast<double>(tiltCols)
                                -std::tan(static_cast<double>(angle)*std::acos(-1.0)/180.0)*(static_cast<double>(z)-static_cast<double>(pivot));
            for (size_t y=20UL; y<44UL; ++y)
            {
                const double position = axis+static_cast<double>(y+1UL)-0.5*static_cast<double>(tiltCols);
                const double value    = static_cast<double>(slice[y*tiltCols+tiltCols/2UL]);
                const bool ok = nearest ? (position-1.001<value) && (value<position+0.001) : std::fabs(value-position)<1.0e-4;
                ASSERT_TRUE(ok) << (bp->Name()+", slice "+std::to_string(z)+", row "+std::to_string(y)+": "+std::to_string(value)
                             +", expected "+std::to_string(position));
            }
        }
    }
}

// The correction by 0 degrees gives the same slices as no correction, also at the borders of the projections
TEST(TStdBackProjectors, test_TiltCorrectionZeroAngle)
{
    const auto projections = tiltTestProjections(20UL);
    auto corrected = allBackProjectors();
    auto plain     = allBackProjectors();
    for (size_t i=0; i<plain.size(); ++i)
    {
        backProject(*corrected[i],tiltConfig(true,0.0f,10.0f),projections,0UL,tiltSlices);
        backProject(*plain[i],tiltConfig(false,0.0f,0.0f),projections,0UL,tiltSlices);
        for (size_t z=0; z<tiltSlices; ++z)
        {
            const auto a = corrected[i]->GetSlice(z), b = plain[i]->GetSlice(z);
            for (size_t p=0; p<b.Size(); ++p)
                ASSERT_TRUE(a[p]==b[p]) << (plain[i]->Name()+", slice "+std::to_string(z)+", pixel "+std::to_string(p));
        }
    }
}

// The same slices for any division into blocks, and with and without threads
TEST(TStdBackProjectors, test_TiltCorrectionBlocks)
{
    const auto projections = tiltTestProjections(20UL);
    const auto config = tiltConfig(true,-3.0f,30.0f);

    MultiProjectionBP serial;
    backProject(serial,config,projections,0UL,tiltSlices);
    for (auto & bp : allBackProjectors())
    {
        const bool nearest = dynamic_cast<NearestNeighborBP *>(bp.get())!=nullptr;
        NearestNeighborBP nearestReference;
        if (nearest)
            backProject(nearestReference,config,projections,0UL,tiltSlices);
        StdBackProjectorBase & reference = nearest ? static_cast<StdBackProjectorBase &>(nearestReference) : serial;

        const std::vector<size_t> blocks = {0UL,4UL,40UL,tiltSlices};
        for (size_t block=1; block<blocks.size(); ++block)
        {
            const size_t first = blocks[block-1];
            backProject(*bp,config,projections,first,blocks[block]);
            for (size_t z=first; z<blocks[block]; ++z)
            {
                const auto a = bp->GetSlice(z-first), b = reference.GetSlice(z);
                for (size_t p=0; p<b.Size(); ++p)
                    ASSERT_TRUE(a[p]==b[p]) << (bp->Name()+", slice "+std::to_string(z)+", pixel "+std::to_string(p));
            }
        }
    }
}

// The estimator of MuhRec gives the center and the sign of the angle that the back-projectors need (see test_TiltCorrection).
// The center needs NICoreLib 4.7.1.
TEST(TStdBackProjectors, test_CenterEstimator)
{
    const size_t cols = 200UL, rows = 200UL;
    const double tilt = 2.0, pivot = 100.0;
    kipl::base::TImage<float,2> p0({cols,rows}), p180({cols,rows});
    for (size_t v=0; v<rows; ++v)
    {
        const double axis = 100.0-std::tan(tilt*std::acos(-1.0)/180.0)*(static_cast<double>(v)-pivot);
        for (size_t u=0; u<cols; ++u)
        {   // A spot 10 pixels from the axis, at 180 degrees on the other side
            const double x = static_cast<double>(u)-axis;
            p0[v*cols+u]   = static_cast<float>(std::exp(-0.005*(x-10.0)*(x-10.0)));
            p180[v*cols+u] = static_cast<float>(std::exp(-0.005*(x+10.0)*(x+10.0)));
        }
    }
    ImagingAlgorithms::TomoCenter estimator;
    for (const auto method : {ImagingAlgorithms::TomoCenter::leastSquare,ImagingAlgorithms::TomoCenter::correlation})
    {
        float center = 0.0f, angle = 0.0f, pivotRow = 0.0f;
        estimator.estimate(p0,p180,method,{0UL,0UL,cols,rows},true,center,angle,pivotRow);
        const std::string msg = "method "+std::to_string(method)+", center "+std::to_string(center)+", angle "+std::to_string(angle)
                                +", pivot "+std::to_string(pivotRow);
        const double axis = 100.0-std::tan(tilt*std::acos(-1.0)/180.0)*(static_cast<double>(pivotRow)-pivot);
        ASSERT_TRUE(std::fabs(static_cast<double>(center)-axis)<0.2) << msg;
        ASSERT_TRUE(std::fabs(static_cast<double>(angle)-tilt)<0.1) << msg;
    }
}
