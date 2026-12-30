#include <QtTest>
#include <QDebug>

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

class TStdBackProjectors : public QObject
{
    Q_OBJECT

public:
    TStdBackProjectors();
    ~TStdBackProjectors();

private slots:
    void test_GetModuleList();
    void test_MultiProjBP_Initialize();
    void test_MultiProjBPparallel_Initialize();
    void test_NNMultiProjBP_Initialize();
    void test_AllProjectionsUsed_data();
    void test_AllProjectionsUsed();

};

TStdBackProjectors::TStdBackProjectors()
{

}

TStdBackProjectors::~TStdBackProjectors()
{

}

void TStdBackProjectors::test_GetModuleList()
{
    std::map<std::string, std::map<std::string, std::string> > modulelist;
    GetModuleList("muhrecbp", reinterpret_cast<void *>(&modulelist));
    qDebug() << modulelist.size();

    QCOMPARE(modulelist.size(),3UL);
}

void TStdBackProjectors::test_MultiProjBP_Initialize()
{
    MultiProjectionBP bp;

}

void TStdBackProjectors::test_MultiProjBPparallel_Initialize()
{

}

void TStdBackProjectors::test_NNMultiProjBP_Initialize()
{

}

void TStdBackProjectors::test_AllProjectionsUsed_data()
{
    QTest::addColumn<size_t>("bufferSize");
    QTest::addColumn<size_t>("count");
    QTest::newRow("one full buffer")                << size_t(16) << size_t(16);
    QTest::newRow("full buffer and one projection") << size_t(16) << size_t(17);
    QTest::newRow("two full buffers and a part")    << size_t(16) << size_t(40);
    QTest::newRow("buffer for one projection")      << size_t(1)  << size_t(3);
    QTest::newRow("buffer 29, full")                << size_t(29) << size_t(29);
    QTest::newRow("buffer 29, 100 projections")     << size_t(29) << size_t(100);
    QTest::newRow("buffer 64, full")                << size_t(64) << size_t(64);
    QTest::newRow("buffer 64, 100 projections")     << size_t(64) << size_t(100);
}

// Projection i has the value i+1 in all pixels: without filter the centre is the sum of these values.
void TStdBackProjectors::test_AllProjectionsUsed()
{
    QFETCH(size_t,bufferSize);
    QFETCH(size_t,count);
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
        QVERIFY2(std::fabs(value-expected)<=1.0e-4f*expected,
                 (bp->Name()+": "+std::to_string(value)+", expected "+std::to_string(expected)).c_str());
    }
}

#ifdef __APPLE__
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
    QTEST_APPLESS_MAIN(TStdBackProjectors)
    #pragma clang diagnostic pop
#else
    QTEST_APPLESS_MAIN(TStdBackProjectors)
#endif


#include "tst_StdBackProjectors.moc"
