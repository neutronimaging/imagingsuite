//<LICENSE>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <string>
#include <vector>

#include <QString>
#include <QtTest>
#include <QDebug>

#include <MorphSpotCleanModule.h>
#include <SortSpotCleanModule.h>
#include <ModuleException.h>
#include <strings/filenames.h>
#include <io/io_tiff.h>
#include <base/timage.h>
#include <StdPreprocModules.h>
#include <NormPlugins.h>

class TStdPreprocModulesTest : public QObject
{
    Q_OBJECT

public:
    TStdPreprocModulesTest();

private Q_SLOTS:
    void testGetModuleList();
    void testFullLogNorm();
    void testMorpSpotClean_Initialize();
    void testMorpSpotClean_Process();
    void testSortSpotClean_SmallBlock();
    void testSortSpotClean_Settings();
};

TStdPreprocModulesTest::TStdPreprocModulesTest()
{

}

void TStdPreprocModulesTest::testGetModuleList()
{
    std::map<std::string, std::map<std::string, std::string> > modulelist;
    GetModuleList("muhrec", reinterpret_cast<void *>(&modulelist));
    qDebug() << modulelist.size();

    QCOMPARE(modulelist.size(),22UL);
}

namespace {
// Gives access to the reference images, which are otherwise read from files
class FullLogNormTester : public FullLogNorm
{
public:
    using NormBase::SetReferenceImages; // virtual: calls that of FullLogNorm
};
}

// Projections with different doses. With dose correction the result does not depend on the dose, without (issue 822:
// crash, or the projections were corrected but not the references) it is -log((projection-dark)/(flat-dark)).
void TStdPreprocModulesTest::testFullLogNorm()
{
    const size_t cols = 7UL, rows = 5UL, count = 3UL;
    const std::vector<float> doses = {100.0f,200.0f,50.0f};
    const float dark = 10.0f, transmission = 0.25f;

    for (int references=0; references<4; ++references)
    {
        const bool useOB = (references & 1)!=0;
        const bool useDC = (references & 2)!=0;
        for (bool useDose : {true,false})
        {
            const std::string label = std::string(useOB ? "OB " : "") + (useDC ? "DC " : "") + (useDose ? "dose" : "no dose");
            ReconConfig config("");
            config.ProjectionInfo.nOBCount = useOB ? 1 : 0;
            config.ProjectionInfo.nDCCount = useDC ? 1 : 0;

            FullLogNormTester module;
            auto parameters = module.GetParameters();
            parameters["usenormregion"] = useDose ? "true" : "false";
            QCOMPARE(module.Configure(config,parameters),0);

            const float bias = useDC ? dark : 0.0f;
            kipl::base::TImage<float,2> flatImage({cols,rows}), darkImage({cols,rows});
            kipl::base::TImage<float,3> img({cols,rows,count});
            for (size_t i=0; i<cols*rows; ++i)
            {
                const float response = 1.0f+0.1f*static_cast<float>(i);
                flatImage[i] = response+bias;
                darkImage[i] = bias;
                for (size_t j=0; j<count; ++j)
                    img[i+j*cols*rows] = transmission*response*doses[j]+bias;
            }
            if (references!=0)
                module.SetReferenceImages(darkImage,flatImage); // dose of the references is 1

            std::map<std::string,std::string> coeff = {{"dose","100 200 50"}};
            module.Process(img,coeff);

            for (size_t j=0; j<count; ++j)
                for (size_t i=0; i<cols*rows; ++i)
                {
                    const float response = 1.0f+0.1f*static_cast<float>(i);
                    const float expected = -std::log(transmission*(useOB ? 1.0f : response)*(useDose ? 1.0f : doses[j]));
                    const float result   = img[i+j*cols*rows];
                    QVERIFY2(std::fabs(result-expected)<1.0e-5f,
                             (label+", projection "+std::to_string(j)+": "+std::to_string(result)+" instead of "+std::to_string(expected)).c_str());
                }
        }
    }
}

void TStdPreprocModulesTest::testMorpSpotClean_Initialize()
{
    MorphSpotCleanModule msm(nullptr);

    std::vector<size_t> roi={10,100,990,110};
    msm.SetROI(roi);
    ReconConfig config("");

#ifndef _DEBUG
    std::string confname = "../imagingsuite/frameworks/tomography/data/ReconConfig_MorphSpotClean.xml";
#else
    std::string confname = "../../imagingsuite/frameworks/tomography/data/ReconConfig_MorphSpotClean.xml";
#endif

    kipl::strings::filenames::CheckPathSlashes(confname,false);
    try {
    config.LoadConfigFile(confname,"reconstructor");

    } catch (ModuleException &e) {
        qDebug() << e.what();
        return;
    }
    qDebug() << config.modules[1].m_sModule.c_str();
    try {
        msm.Configure(config,config.modules[1].parameters); // index 1 is the morphspotclean in the config file.
    }
    catch (ModuleException &e) {
        qDebug() << "Error "<< e.what();
    }
    catch (kipl::base::KiplException &e) {
        qDebug() << "Error "<< e.what();
    }
    catch (std::exception &e){
        qDebug() << "std Error "<< e.what();
    }

    std::map<std::string,std::string> expect = {
    {"clampdata","false"},
    {"cleanmethod","morphcleanreplace"},
    {"connectivity","conn4"},
    {"detectionmethod","morphdetectpeaks"},
    {"edgesmooth","5"},
    {"maxarea","30"},
    {"maxlevel","7"},
    {"minlevel","-0.1"},
    {"removeinfnan","false"},
    {"sigma","0.01 0.01"},
    {"threading","false"},
    {"threshold","0.1 0.1"},
    {"transpose","false"}
    };

    auto pars = msm.GetParameters();

    for (auto & exp : expect)
    {
        auto it = pars.find(exp.first);
        if (it != pars.end())
        {
            QCOMPARE(it->second,exp.second);
        }
        else {
            QFAIL(exp.first.c_str());
        }
    }
}

void TStdPreprocModulesTest::testMorpSpotClean_Process()
{
    MorphSpotCleanModule msm(nullptr);

    std::vector<size_t> roi={10,100,990,110};
    msm.SetROI(roi);
    ReconConfig config("");

#ifndef _DEBUG
    std::string confname = "../imagingsuite/frameworks/tomography/data/ReconConfig_MorphSpotClean.xml";
    std::string imgname  = "../imagingsuite/frameworks/tomography/data/woodsino_0200.tif";
#else
    std::string confname = "../../imagingsuite/frameworks/tomography/data/ReconConfig_MorphSpotClean.xml";
    std::string imgname  = "../../imagingsuite/frameworks/tomography/data/woodsino_0200.tif";
#endif

    kipl::strings::filenames::CheckPathSlashes(confname,false);
    try {
        config.LoadConfigFile(confname,"reconstructor");
        msm.Configure(config,config.modules[1].parameters);
    } catch (ModuleException &e) {
        qDebug() << e.what();
        return;
    }

    kipl::base::TImage<float,2> img;
    kipl::strings::filenames::CheckPathSlashes(imgname,false);
    kipl::io::ReadTIFF(img,imgname.c_str());
    size_t nLines = std::min<size_t>(40,img.Size(1));
 //   size_t dims[3]={img.Size(0),nLines,8};
    kipl::base::TImage<float,3> img3;

    for (size_t i=0; i<nLines; ++i) {
        std::copy_n(img.GetDataPtr(),nLines*img.Size(0),img.GetLinePtr(0,i));
    }

    msm.Process(img,config.modules[1].parameters);

 //   msm.Process(img3,config.modules[1].parameters);


}


namespace {
kipl::base::TImage<float,3> spotProjections(size_t rows, float spot, size_t &pos)
{
    const size_t cols = 64UL;
    kipl::base::TImage<float,3> img({cols,rows,3UL});
    for (size_t i=0; i<img.Size(); ++i)
        img[i] = 1.0f + 0.01f*static_cast<float>((i*7919UL)%101UL)/101.0f;
    pos = (rows/2UL)*cols+cols/2UL;
    img[pos] = spot;
    return img;
}
}

// Issue 854: a slice block with fewer rows than the patch size terminated the program
void TStdPreprocModulesTest::testSortSpotClean_SmallBlock()
{
    SortSpotCleanModule module(nullptr);
    ReconConfig config("");
    auto parameters = module.GetParameters();
    parameters["threshold"] = "3";
    QCOMPARE(module.Configure(config,parameters),0);

    std::map<std::string,std::string> coeff;
    for (size_t rows : {1UL,8UL,31UL,32UL,40UL})
    {
        size_t pos = 0UL;
        auto img = spotProjections(rows,5.0f,pos);
        module.Process(img,coeff);
        QVERIFY2(std::fabs(img[pos]-1.005f)<0.01f,std::to_string(rows).c_str());
    }
}

// The settings must reach the cleaner
void TStdPreprocModulesTest::testSortSpotClean_Settings()
{
    SortSpotCleanModule module(nullptr);
    ReconConfig config("");
    auto parameters = module.GetParameters();
    parameters["threshold"]       = "1";
    parameters["thresholdmethod"] = "Absolute";
    std::map<std::string,std::string> coeff;

    size_t pos = 0UL;
    const auto original = spotProjections(64UL,5.0f,pos);
    float mean4 = (original[pos-1UL]+original[pos+1UL]+original[pos-64UL]+original[pos+64UL])/4.0f;
    float mean8 = mean4/2.0f+(original[pos-65UL]+original[pos-63UL]+original[pos+63UL]+original[pos+65UL])/8.0f;
    QVERIFY(std::fabs(mean4-mean8)>1.0e-4f);

    for (const auto &item : std::map<std::string,float>{{"conn4",mean4},{"conn8",mean8}})
    {
        auto img = original;
        img.Clone();
        parameters["connectivity"] = item.first;
        QCOMPARE(module.Configure(config,parameters),0);
        module.Process(img,coeff);
        QVERIFY2(std::fabs(img[pos]-item.second)<1.0e-5f,item.first.c_str());
    }

    auto img = original;
    img.Clone();
    img[10] = std::numeric_limits<float>::quiet_NaN();
    parameters["removeinfnan"] = "true";
    parameters["clampdata"]    = "true";
    parameters["minlevel"]     = "1.002";
    parameters["maxlevel"]     = "1.005";
    QCOMPARE(module.Configure(config,parameters),0);
    module.Process(img,coeff);
    QCOMPARE(img[10],1.005f);
    const auto range = std::minmax_element(img.GetDataPtr(),img.GetDataPtr()+img.Size());
    QCOMPARE(*range.first,1.002f);
    QCOMPARE(*range.second,1.005f);

    // The patch size decides which pixels the threshold is calculated from
    parameters = module.GetParameters();
    parameters["clampdata"]       = "false";
    parameters["threshold"]       = "2";
    parameters["thresholdmethod"] = "ConfidenceInterval";
    std::vector<kipl::base::TImage<float,3>> results;
    for (const char * size : {"8","64"})
    {
        parameters["patchsize"] = size;
        QCOMPARE(module.Configure(config,parameters),0);
        auto res = original;
        res.Clone();
        module.Process(res,coeff);
        results.push_back(res);
    }
    size_t differences = 0UL;
    for (size_t i=0; i<original.Size(); ++i)
        differences += results[0][i]!=results[1][i] ? 1UL : 0UL;
    QVERIFY(differences>0UL);
}

#ifdef __APPLE__
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wgnu-zero-variadic-macro-arguments"
    QTEST_APPLESS_MAIN(TStdPreprocModulesTest)
    #pragma clang diagnostic pop
#else
    QTEST_APPLESS_MAIN(TStdPreprocModulesTest)
#endif


// QTEST_APPLESS_MAIN(TStdPreprocModulesTest)

#include "tst_StdPreprocModules.moc"
