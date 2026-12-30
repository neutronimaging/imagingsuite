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
#include <ReconException.h>
#include <strings/filenames.h>
#include <io/io_tiff.h>
#include <base/timage.h>
#include <math/image_statistics.h>
#include <StdPreprocModules.h>
#include <NormPlugins.h>
#include <ISSfilter.h>
#include <scalespace/ISSfilter2D.h>

class TStdPreprocModulesTest : public QObject
{
    Q_OBJECT

public:
    TStdPreprocModulesTest();

private Q_SLOTS:
    void testGetModuleList();
    void testFullLogNorm();
    void testNormModules_data();
    void testNormModules();
    void testNormModules_RepeatSinogram();
    void testNormModules_WrongSize();
    void testLogProjection();
    void testSingleProjectionModules();
    void testMorpSpotClean_Initialize();
    void testMorpSpotClean_Process();
    void testSortSpotClean_SmallBlock();
    void testSortSpotClean_Settings();
    void testISSfilter_data();
    void testISSfilter();
    void testSpotClean();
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

namespace {
// Gives access to the reference images and their doses, which are otherwise read from files
template <class Module>
class NormTester : public Module
{
public:
    using NormBase::SetReferenceImages; // virtual: calls that of the module
    void setReferences(kipl::base::TImage<float,2> dark, kipl::base::TImage<float,2> flat, float darkDose, float flatDose)
    {
        this->fDarkDose = darkDose;
        this->fFlatDose = flatDose;
        SetReferenceImages(dark,flat);
    }
};

struct NormCase
{
    bool logarithm; // FullLogNorm, otherwise FullNorm
    bool useOB;
    bool useDC;
    bool useDose;
    bool useLUT;
    bool volume;    // all projections in one call, otherwise one by one
};

const std::vector<float> normDoses = {100.0f,200.0f,50.0f,3.5f,1.0f}; // the last two: less than 1 or negative without dark dose
const float normDarkDose = 3.0f, normFlatDose = 2.0f;

struct NormData
{
    NormData(size_t cols, size_t rows) :
        flat({cols,rows}), dark({cols,rows}), projections({cols,rows,normDoses.size()})
    {
        for (size_t i=0; i<flat.Size(); ++i)
        {
            dark[i] = static_cast<float>((i*31UL)%17UL);
            flat[i] = 1000.0f+static_cast<float>((i*7919UL)%1009UL)+0.25f;
            if (i%53UL==5UL)
                flat[i] = i%2UL ? 0.0f : -4.0f; // no signal
        }
        for (size_t i=0; i<projections.Size(); ++i)
        {
            projections[i] = 20.0f+static_cast<float>((i*104729UL)%4999UL)+0.375f;
            if (i%41UL==7UL)
                projections[i] = i%2UL ? 0.0f : -2.5f;
            if (i%3UL==1UL)
                projections[i] = std::floor(projections[i]); // the look-up table has integers
            if (i%499UL==3UL)
                projections[i] = 0.25f+static_cast<float>(i%2UL); // little signal
            if (i%997UL==11UL)
                projections[i] = 70000.0f; // above the range of the table
        }
    }
    kipl::base::TImage<float,2> flat;
    kipl::base::TImage<float,2> dark;
    kipl::base::TImage<float,3> projections;
};

// The calculation of the modules for one pixel. The look-up table must not change the result.
float normalizedPixel(const NormCase &c, const NormData &data, size_t pixel, size_t projection)
{
    const float dark  = c.useDC ? data.dark[pixel] : 0.0f;
    const float flat  = data.flat[pixel]-dark;
    const float value = data.projections[pixel+projection*data.flat.Size()]-dark;

    auto doseOf = [&c](size_t idx) {
        if (!c.useDose)
            return 1.0f;
        const float dose = normDoses[idx]-(c.useDC ? normDarkDose : 0.0f);
        return dose<(c.volume ? 1.0f : std::numeric_limits<float>::min()) ? 1.0f : dose;
    };
    const float dose = doseOf(projection);

    if (!c.logarithm)
    {
        const float invFlat = !c.useOB || flat<=0.0f ? 1.0f : 1.0f/(flat/normFlatDose);
        return value<=0.0f ? 0.0f : invFlat*value/dose;
    }

    const float logFlat = !c.useOB || flat<=0.0f ? 0.0f : std::log(flat/normFlatDose);
    return value<=0.0f ? 0.0f : logFlat-std::log(value)+std::log(dose);
}

template <class Module>
void configureNorm(NormTester<Module> &module, const NormCase &c, const NormData &data,
                   ReconConfig::cProjections::eImageType type = ReconConfig::cProjections::ImageType_Projections)
{
    ReconConfig config("");
    config.ProjectionInfo.nOBCount  = c.useOB ? 1 : 0;
    config.ProjectionInfo.nDCCount  = c.useDC ? 1 : 0;
    config.ProjectionInfo.imagetype = type;
    auto parameters = module.GetParameters();
    parameters["usenormregion"] = c.useDose ? "true" : "false";
    parameters["uselut"]        = c.useLUT  ? "true" : "false";
    module.Configure(config,parameters);

    kipl::base::TImage<float,2> flat, dark; // the module changes the images: give it copies
    if (c.useOB)
    {
        flat = data.flat;
        flat.Clone();
    }
    if (c.useDC)
    {
        dark = data.dark;
        dark.Clone();
    }
    module.setReferences(dark,flat,c.useDC ? normDarkDose : 0.0f,c.useOB ? normFlatDose : 1.0f);
}

template <class Module>
kipl::base::TImage<float,3> runNorm(const NormCase &c, const NormData &data)
{
    NormTester<Module> module;
    configureNorm(module,c,data);

    auto result = data.projections;
    result.Clone();
    std::map<std::string,std::string> coeff;
    if (c.volume)
    {
        coeff["dose"] = "100 200 50 3.5 1";
        module.Process(result,coeff);
        return result;
    }

    const size_t N = data.flat.Size();
    for (size_t j=0; j<normDoses.size(); ++j)
    {
        kipl::base::TImage<float,2> img(data.flat.dims());
        std::copy_n(result.GetDataPtr()+j*N,N,img.GetDataPtr());
        coeff["dose"] = std::to_string(normDoses[j]);
        module.Process(img,coeff);
        std::copy_n(img.GetDataPtr(),N,result.GetDataPtr()+j*N);
    }
    return result;
}
}

void TStdPreprocModulesTest::testNormModules_data()
{
    QTest::addColumn<int>("settings");
    for (int i=0; i<64; ++i)
    {
        std::string label = i & 1 ? "FullLogNorm" : "FullNorm";
        label += i &  2 ? " OB"     : "";
        label += i &  4 ? " DC"     : "";
        label += i &  8 ? " dose"   : "";
        label += i & 16 ? " LUT"    : "";
        label += i & 32 ? " volume" : " projections";
        QTest::newRow(label.c_str()) << i;
    }
}

// All settings of FullLogNorm and FullNorm, also for pixels without signal. The images are smaller and larger than the
// blocks that are processed in parallel.
void TStdPreprocModulesTest::testNormModules()
{
    QFETCH(int,settings);
    const NormCase c = {(settings & 1)!=0, (settings & 2)!=0, (settings & 4)!=0,
                        (settings & 8)!=0, (settings & 16)!=0, (settings & 32)!=0};

    // Not possible: single projections without open beam
    const bool possible = c.useOB || c.volume;

    for (const auto &size : std::vector<std::vector<size_t>>{{13UL,5UL},{307UL,331UL}})
    {
        const NormData data(size[0],size[1]);
        auto run = [&]() { return c.logarithm ? runNorm<FullLogNorm>(c,data) : runNorm<FullNorm>(c,data); };
        if (!possible)
        {
            QVERIFY_THROWS_EXCEPTION(ReconException,run());
            continue;
        }

        const auto result = run();
        if (c.useLUT)
        {
            NormCase direct = c;
            direct.useLUT = false;
            const auto other = c.logarithm ? runNorm<FullLogNorm>(direct,data) : runNorm<FullNorm>(direct,data);
            size_t differences = 0UL;
            for (size_t i=0; i<result.Size(); ++i)
                differences += result[i]!=other[i] ? 1UL : 0UL;
            QCOMPARE(differences,0UL);
        }

        const size_t N = data.flat.Size();
        for (size_t j=0; j<normDoses.size(); ++j)
            for (size_t i=0; i<N; ++i)
            {
                const float expected = normalizedPixel(c,data,i,j);
                const float value    = result[i+j*N];
                if (!(std::fabs(value-expected)<=2.0e-6f*std::max(1.0f,std::fabs(expected))))
                    QFAIL(("pixel "+std::to_string(i)+", projection "+std::to_string(j)+": "+
                           std::to_string(value)+" instead of "+std::to_string(expected)).c_str());
            }
    }
}

// Repeated sinogram: the first line of the open beam image is used for all lines
void TStdPreprocModulesTest::testNormModules_RepeatSinogram()
{
    const NormCase c = {true,true,true,false,false,true};
    NormData data(13UL,5UL);
    NormTester<FullLogNorm> module;
    configureNorm(module,c,data,ReconConfig::cProjections::ImageType_Proj_RepeatSinogram);
    auto result = data.projections;
    result.Clone();
    std::map<std::string,std::string> coeff;
    module.Process(result,coeff);

    const size_t cols = data.flat.Size(0);
    for (size_t i=0; i<data.flat.Size(); ++i)
    {
        const float flat  = data.flat[i%cols]-data.dark[i%cols];
        const float value = data.projections[i]-data.dark[i];
        const float expected = value<=0.0f ? 0.0f : (flat<=0.0f ? 0.0f : std::log(flat/normFlatDose))-std::log(value);
        QVERIFY(std::fabs(result[i]-expected)<1.0e-5f);
    }
}

void TStdPreprocModulesTest::testNormModules_WrongSize()
{
    const NormCase c = {true,true,true,false,false,true};
    const NormData data(13UL,5UL);
    kipl::base::TImage<float,2> img({13UL,6UL});
    kipl::base::TImage<float,3> volume({13UL,6UL,2UL});
    std::map<std::string,std::string> coeff;

    NormTester<FullLogNorm> logNorm;
    configureNorm(logNorm,c,data);
    QVERIFY_THROWS_EXCEPTION(ReconException,logNorm.Process(img,coeff));
    QVERIFY_THROWS_EXCEPTION(ReconException,logNorm.Process(volume,coeff));

    for (bool useOB : {true,false})
        for (bool useDC : {true,false})
        {
            if (!useOB && !useDC)
                continue;
            NormTester<FullNorm> norm;
            configureNorm(norm,{false,useOB,useDC,false,false,true},data);
            QVERIFY_THROWS_EXCEPTION(ReconException,norm.Process(img,coeff));
            QVERIFY_THROWS_EXCEPTION(ReconException,norm.Process(volume,coeff));
        }
}

void TStdPreprocModulesTest::testLogProjection()
{
    const NormData data(307UL,331UL);
    LogProjection module;
    ReconConfig config("");
    module.Configure(config,{{"factor","-2"}});
    std::map<std::string,std::string> coeff;

    auto volume = data.projections;
    volume.Clone();
    module.Process(volume,coeff);
    kipl::base::TImage<float,2> img(data.flat.dims());
    std::copy_n(data.projections.GetDataPtr(),img.Size(),img.GetDataPtr());
    module.Process(img,coeff);

    for (size_t i=0; i<volume.Size(); ++i)
    {
        const float value    = data.projections[i];
        const float expected = value<=0.0f ? 0.0f : -2.0f*std::log(value);
        QVERIFY(std::fabs(volume[i]-expected)<1.0e-5f);
        if (i<img.Size())
            QVERIFY(std::fabs(img[i]-expected)<1.0e-5f);
    }
}

namespace {
// The dose region cannot be configured from outside
template <class Module>
class RegionTester : public Module
{
public:
    void setRegion(bool use, const std::vector<size_t> &region, float flatDose)
    {
        this->bUseNormROI = use;
        this->nNormRegion = region;
        this->fFlatDose   = flatDose;
    }
};
}

// NegLogProjection and DoseWeightProjection are in no module list, but they are kept
void TStdPreprocModulesTest::testSingleProjectionModules()
{
    const NormData data(307UL,331UL);
    const std::vector<size_t> region = {10UL,20UL,40UL,60UL};
    std::map<std::string,std::string> coeff;

    for (bool useRegion : {false,true})
    {
        kipl::base::TImage<float,2> original(data.flat.dims());
        std::copy_n(data.projections.GetDataPtr(),original.Size(),original.GetDataPtr());
        const float weight = useRegion ? 2.0f/static_cast<float>(kipl::math::RegionMean(original,region)) : 1.0f;

        auto logImage = original;
        logImage.Clone();
        RegionTester<NegLogProjection> logModule;
        logModule.setRegion(useRegion,region,2.0f);
        logModule.Process(logImage,coeff);

        auto doseImage = original;
        doseImage.Clone();
        RegionTester<DoseWeightProjection> doseModule;
        doseModule.setRegion(useRegion,region,2.0f);
        doseModule.Process(doseImage,coeff);

        for (size_t i=0; i<original.Size(); ++i)
        {
            const float value = original[i];
            QVERIFY(std::fabs(logImage[i]-(value<=0.0f ? 0.0f : -std::log(value)+std::log(weight)))<1.0e-5f);
            QVERIFY(std::fabs(doseImage[i]-weight*value)<=1.0e-6f*std::fabs(weight*value));
        }
    }

    // Not implemented
    QVERIFY_THROWS_EXCEPTION(ReconException,InvProjection());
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

void TStdPreprocModulesTest::testISSfilter_data()
{
    QTest::addColumn<bool>("scale");
    QTest::addColumn<bool>("autoScale");
    QTest::newRow("not scaled")          << false << false;
    QTest::newRow("slope and intercept") << true  << false;
    QTest::newRow("automatic")           << true  << true;
}

// Every projection is filtered on its own: the same result for a block of projections, for single projections and with the
// filter of kipl. The projections have different gray levels, automatic scaling must use the values of the right one.
void TStdPreprocModulesTest::testISSfilter()
{
    QFETCH(bool,scale);
    QFETCH(bool,autoScale);
    const size_t cols = 67UL, rows = 23UL, count = 48UL, N = cols*rows;

    ISSfilter module;
    ReconConfig config("");
    auto parameters = module.GetParameters();
    parameters["N"]         = "5";
    parameters["tau"]       = "0.02";
    parameters["lambda"]    = "1";
    parameters["alpha"]     = "0.25";
    parameters["scaledata"] = scale ? "true" : "false";
    parameters["autoscale"] = autoScale ? "true" : "false";
    parameters["slope"]     = "0.5";
    parameters["intercept"] = "0.25";
    QCOMPARE(module.Configure(config,parameters),0);

    kipl::base::TImage<float,3> volume({cols,rows,count});
    for (size_t i=0; i<volume.Size(); ++i)
        volume[i] = static_cast<float>(1UL+i/N)*(1.0f+0.3f*static_cast<float>((i*7919UL)%101UL)/101.0f);
    auto original = volume;
    original.Clone();

    std::map<std::string,std::string> coeff;
    module.Process(volume,coeff);

    size_t changed = 0UL;
    for (size_t j=0; j<count; ++j)
    {
        kipl::base::TImage<float,2> single({cols,rows}), reference({cols,rows});
        std::copy_n(original.GetDataPtr()+j*N,N,single.GetDataPtr());
        std::copy_n(original.GetDataPtr()+j*N,N,reference.GetDataPtr());

        module.Process(single,coeff);

        float slope = scale ? 0.5f : 1.0f, intercept = scale ? 0.25f : 0.0f;
        if (autoScale)
        {
            const auto stats = kipl::math::statistics(reference.GetDataPtr(),N);
            intercept = -static_cast<float>(stats.first);
            slope     = 1.0f/static_cast<float>(stats.second);
        }
        for (size_t i=0; i<N; ++i)
            reference[i] = reference[i]*slope+intercept;
        akipl::scalespace::ISSfilter<float> filter;
        filter.Process(reference,0.02f,1.0f,0.25f,5);

        for (size_t i=0; i<N; ++i)
        {
            const std::string label = "pixel "+std::to_string(i)+", projection "+std::to_string(j);
            const float value = volume[i+j*N];
            QVERIFY2(value==single[i],label.c_str());
            QVERIFY2(std::fabs(value-(reference[i]-intercept)/slope)<=1.0e-5f*static_cast<float>(count),label.c_str());
            changed += value!=original[i+j*N] ? 1UL : 0UL;
        }
    }
    QVERIFY(changed>volume.Size()/2UL);
}

// The old spot cleaning is not in the module list but can be loaded by its name
void TStdPreprocModulesTest::testSpotClean()
{
    char application[] = "muhrec", name[] = "SpotClean";
    auto module = static_cast<PreprocModuleBase *>(GetModule(application,name,nullptr));
    QVERIFY(module!=nullptr);
    QCOMPARE(module->ModuleName(),std::string("SpotClean"));

    const size_t cols = 64UL, rows = 40UL, spot = 20UL*cols+30UL;
    kipl::base::TImage<float,2> img({cols,rows});
    for (size_t i=0; i<img.Size(); ++i)
        img[i] = 1.0f+0.01f*static_cast<float>((i*7919UL)%101UL)/101.0f;
    img[spot] = 5.0f;
    auto original = img;
    original.Clone();

    ReconConfig config("");
    std::map<std::string,std::string> coeff;
    module->Configure(config,coeff);
    module->Process(img,coeff);

    QVERIFY(std::fabs(img[spot]-1.005f)<0.01f);
    for (size_t i=0; i<img.Size(); ++i)
        if (i!=spot)
            QVERIFY(std::fabs(img[i]-original[i])<0.011f);
    Destroy(application,module);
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
