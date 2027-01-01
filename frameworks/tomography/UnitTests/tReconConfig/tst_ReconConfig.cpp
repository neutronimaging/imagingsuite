//<LICENSE>


// add necessary includes here
#include <nicore_test.h>

#include <filesystem>
#include <fstream>
#include <list>
#include <set>
#include <sstream>
#include <string>

#include <ModuleException.h>
#include <ReconConfig.h>
#include <base/KiplException.h>
#include <strings/filenames.h>

TEST(ReconConfigTests, testConfigEnums)
{
    // GTEST_SKIP() << "No implemented";
    // //    enum2string();
    // NICORE_COMPARE(enum2string(kipl::logging::Logger::LogDebug).c_str(), "debug");
    // NICORE_COMPARE(enum2string(kipl::logging::Logger::LogVerbose).c_str(), "verbose");
    // NICORE_COMPARE(enum2string(kipl::logging::Logger::LogMessage).c_str(), "message");
    // NICORE_COMPARE(enum2string(kipl::logging::Logger::LogWarning).c_str(), "warning");
    // NICORE_COMPARE(enum2string(kipl::logging::Logger::LogError).c_str(), "error");

    // //    string2enum();
    // kipl::logging::Logger::LogLevel level;
    // string2enum("debug",level);
    // NICORE_COMPARE(level, kipl::logging::Logger::LogDebug);
    // string2enum("verbose",level);
    // NICORE_COMPARE(level, kipl::logging::Logger::LogVerbose);
    // string2enum("message",level);
    // NICORE_COMPARE(level, kipl::logging::Logger::LogMessage);
    // string2enum("warning",level);
    // NICORE_COMPARE(level, kipl::logging::Logger::LogWarning);
    // string2enum("error",level);
    // NICORE_COMPARE(level, kipl::logging::Logger::LogError);
}

TEST(ReconConfigTests, testScanTypeEnum)
{
    std::map<std::string,ReconConfig::cProjections::eScanType> testData;
    testData["sequential"]=ReconConfig::cProjections::SequentialScan;
    testData["goldensection"]=ReconConfig::cProjections::GoldenSectionScan;
    testData["invgoldensection"]=ReconConfig::cProjections::InvGoldenSectionScan;

    ReconConfig::cProjections::eScanType st;

    for (auto item : testData)
    {
        NICORE_COMPARE(enum2string(item.second), item.first);

        string2enum(item.first,st);
        NICORE_COMPARE(st, item.second);
    }
}

TEST(ReconConfigTests, testSkipEnums)
{
    ReconConfig::cProjections::eSkipListMode mode;

    NICORE_COMPARE(enum2string(ReconConfig::cProjections::SkipMode_Skip), "skip");
    NICORE_COMPARE(enum2string(ReconConfig::cProjections::SkipMode_Drop), "drop");  

    string2enum("skip",mode);
    NICORE_COMPARE(mode, ReconConfig::cProjections::SkipMode_Skip);
    string2enum("drop",mode);
    NICORE_COMPARE(mode, ReconConfig::cProjections::SkipMode_Drop);

}
TEST(ReconConfigTests, testCLIArgs)
{
    ReconConfig config("path");

    NICORE_COMPARE(config.appPath(), std::string("path"));

    std::vector<std::string> arguserinfo = {"muhrec","-f","config.xml",
        "userinformation:operator=pelle",      
        "userinformation:instrument=testbeamline",
        "userinformation:projectnumber=Q1234", 
        "userinformation:sample=rubberduck",
        "userinformation:comment=bathtub"
    };

    config.GetCommandLinePars(arguserinfo);
    NICORE_COMPARE(config.UserInformation.sOperator, std::string("pelle"));
    NICORE_COMPARE(config.UserInformation.sInstrument, std::string("testbeamline"));
    NICORE_COMPARE(config.UserInformation.sProjectNumber, std::string("Q1234"));
    NICORE_COMPARE(config.UserInformation.sSample, std::string("rubberduck"));
    NICORE_COMPARE(config.UserInformation.sComment, std::string("bathtub"));

    std::vector<std::string> argsystem ={"muhrec","-f","config.xml",
        "system:memory=1234",
        "system:loglevel=error",
        "system:validate=false",
        "system:maxthreads=123",
        "system:threadmethod=threadingOpenMP" // Setting of earlier versions, ignored
    };

    config.GetCommandLinePars(argsystem);
    NICORE_COMPARE(config.System.nMemory, 1234UL);
    NICORE_COMPARE(config.System.eLogLevel, kipl::logging::Logger::LogError);
    NICORE_COMPARE(config.System.bValidateData, false);
    NICORE_COMPARE(config.System.nMaxThreads, 123UL);
    ASSERT_TRUE(config.WriteXML().find("threadmethod")==std::string::npos);

    std::string filemask = "/home/tester/proj_####.fits";
    kipl::strings::filenames::CheckPathSlashes(filemask,false); 
    std::string path = "/shared/data";
    kipl::strings::filenames::CheckPathSlashes(path,true); 
    std::string refpath = "/shared/ref";
    kipl::strings::filenames::CheckPathSlashes(refpath,true); 
    std::string obmask = "/home/data/OB_####.fits";
    kipl::strings::filenames::CheckPathSlashes(obmask,false); 
    std::string dcmask = "/home/refdata/DC1_####.fits";
    kipl::strings::filenames::CheckPathSlashes(dcmask,false); 

    std::vector<std::string> argproj ={"muhrec","-f","config.xml",
            "projections:dims=10 11",
            "projections:resolution=0.1 0.2",
            "projections:binning=2.5",
            "projections:margin=10",
            "projections:firstindex=7",
            "projections:lastindex=20",
            "projections:projectionstep=3",
            "projections:repeatline=true",
            "projections:scantype=sequential",
            "projections:imagetype=sinograms",
            "projections:center=3.1415",
            "projections:translation=true",
            "projections:tiltangle=0.123",
            "projections:tiltpivot=456.7",
            "projections:correcttilt=true",
            "projections:filemask="+filemask,
            "projections:path="+path, 
            "projections:referencepath="+refpath, 
            "projections:obfilemask="+obmask,
            "projections:obfirstindex=5",
            "projections:obcount=12",
            "projections:dcfilemask="+dcmask,
            "projections:dcfirstindex=13",
            "projections:dccount=42",
            "projections:roi=5 6 7 8",
            "projections:projroi=2 3 4 5",
            "projections:doseroi=10 20 25 30",
            "projections:scanarc=0.0 150.0",
            // "projections:scanarc0=10.0", must be tested separately as they overwrite scanarc
            // "projections:scanarc1=12.0",
            "projections:rotate=imagerotate270",
            "projections:flip=imageflipvertical",
            "projections:direction=RotationDirCCW",
            "projections:sod=12.0",
            "projections:sdd=23.0",
            "projections:pPoint=1000 1020",
            "projections:skiplistmode=drop"
        };

        config.GetCommandLinePars(argproj);
        NICORE_COMPARE(config.ProjectionInfo.nDims[0], 10UL);
        NICORE_COMPARE(config.ProjectionInfo.nDims[1], 11UL);
        NICORE_COMPARE(config.ProjectionInfo.fResolution[0], 0.1f);
        NICORE_COMPARE(config.ProjectionInfo.fResolution[1], 0.2f);
        NICORE_COMPARE(config.ProjectionInfo.fBinning, 2.5f);
        NICORE_COMPARE(config.ProjectionInfo.nMargin, 10UL);
        NICORE_COMPARE(config.ProjectionInfo.nFirstIndex, 7UL);
        NICORE_COMPARE(config.ProjectionInfo.nLastIndex, 20UL);
        NICORE_COMPARE(config.ProjectionInfo.nProjectionStep, 3UL);
        NICORE_COMPARE(config.ProjectionInfo.bRepeatLine, true);
        NICORE_COMPARE(config.ProjectionInfo.scantype, ReconConfig::cProjections::SequentialScan);   
        NICORE_COMPARE(config.ProjectionInfo.imagetype, ReconConfig::cProjections::ImageType_Sinograms);       
        NICORE_COMPARE(config.ProjectionInfo.fCenter, 3.1415f);   
        NICORE_COMPARE(config.ProjectionInfo.bTranslate, true);
        // NICORE_COMPARE(config.ProjectionInfo.fTiltAngle, 0.123);   // Precision problems of float in the conversion
        NICORE_COMPARE(config.ProjectionInfo.fTiltPivotPosition, 456.7f);    
        NICORE_COMPARE(config.ProjectionInfo.bCorrectTilt, true);
        NICORE_COMPARE(config.ProjectionInfo.sFileMask, filemask);
        NICORE_COMPARE(config.ProjectionInfo.sPath, path);
        NICORE_COMPARE(config.ProjectionInfo.sReferencePath, refpath);
        NICORE_COMPARE(config.ProjectionInfo.sOBFileMask, obmask);
        NICORE_COMPARE(config.ProjectionInfo.nOBFirstIndex, 5);
        NICORE_COMPARE(config.ProjectionInfo.nOBCount, 12);  
        NICORE_COMPARE(config.ProjectionInfo.sDCFileMask, dcmask);
        NICORE_COMPARE(config.ProjectionInfo.nDCFirstIndex, 13UL);
        NICORE_COMPARE(config.ProjectionInfo.nDCCount, 42UL);
        NICORE_COMPARE(config.ProjectionInfo.roi[0], 5);
        NICORE_COMPARE(config.ProjectionInfo.roi[1], 6);
        NICORE_COMPARE(config.ProjectionInfo.roi[2], 7);
        NICORE_COMPARE(config.ProjectionInfo.roi[3], 8);
        NICORE_COMPARE(config.ProjectionInfo.projection_roi[0], 2);
        NICORE_COMPARE(config.ProjectionInfo.projection_roi[1], 3);
        NICORE_COMPARE(config.ProjectionInfo.projection_roi[2], 4);
        NICORE_COMPARE(config.ProjectionInfo.projection_roi[3], 5);
        NICORE_COMPARE(config.ProjectionInfo.dose_roi[0], 10);
        NICORE_COMPARE(config.ProjectionInfo.dose_roi[1], 20);
        NICORE_COMPARE(config.ProjectionInfo.dose_roi[2], 25);
        NICORE_COMPARE(config.ProjectionInfo.dose_roi[3], 30);
        NICORE_COMPARE(config.ProjectionInfo.fScanArc[0], 0.0);
        NICORE_COMPARE(config.ProjectionInfo.fScanArc[1], 150.0);
        NICORE_COMPARE(config.ProjectionInfo.eRotate, kipl::base::ImageRotate270);
        NICORE_COMPARE(config.ProjectionInfo.eFlip, kipl::base::ImageFlipVertical);
        NICORE_COMPARE(config.ProjectionInfo.eDirection, kipl::base::RotationDirCCW);
        NICORE_COMPARE(config.ProjectionInfo.fSOD, 12.0f);
        NICORE_COMPARE(config.ProjectionInfo.fSDD, 23.0f);
        NICORE_COMPARE(config.ProjectionInfo.fpPoint[0], 1000);
        NICORE_COMPARE(config.ProjectionInfo.fpPoint[1], 1020);
        NICORE_COMPARE(config.ProjectionInfo.skipListMode, ReconConfig::cProjections::SkipMode_Drop);

        std::vector<std::string> argmat ={"muhrec","-f","config.xml",
            "matrix:dims=11 12 13",
            "matrix:rotation=45.0",
            "matrix:serialize=true",
            "matrix:path="+path,
            "matrix:matrixname=volume_###.tif",
            "matrix:filetype=TIFFfloatMultiFrame",
            "matrix:firstindex=123",
            "matrix:grayinterval=-10.0 12.3",
            "matrix:useroi=true",
            "matrix:roi=10 20 30 40"
         //   "matrix:voi")          not tested
        };

        config.GetCommandLinePars(argmat);
        NICORE_COMPARE(config.MatrixInfo.nDims[0], 11);
        NICORE_COMPARE(config.MatrixInfo.nDims[1], 12);
        NICORE_COMPARE(config.MatrixInfo.nDims[2], 13);
        NICORE_COMPARE(config.MatrixInfo.fRotation, 45.0f);
        NICORE_COMPARE(config.MatrixInfo.bAutomaticSerialize, true);
        NICORE_COMPARE(config.MatrixInfo.sDestinationPath, path);
        NICORE_COMPARE(config.MatrixInfo.sFileMask, std::string("volume_###.tif"));
        NICORE_COMPARE(config.MatrixInfo.FileType, kipl::io::TIFFfloatMultiFrame);
        NICORE_COMPARE(config.MatrixInfo.nFirstIndex, 123UL);
        NICORE_COMPARE(config.MatrixInfo.fGrayInterval[0], -10.0f);
        NICORE_COMPARE(config.MatrixInfo.fGrayInterval[1], 12.3f);
        NICORE_COMPARE(config.MatrixInfo.bUseROI, true);
        NICORE_COMPARE(config.MatrixInfo.roi[0], 10UL);
        NICORE_COMPARE(config.MatrixInfo.roi[1], 20UL);
        NICORE_COMPARE(config.MatrixInfo.roi[2], 30UL);
        NICORE_COMPARE(config.MatrixInfo.roi[3], 40UL);

}

TEST(ReconConfigTests, testConfigConstructor)
{
    ReconConfig config("");

    NICORE_COMPARE(config.System.nMemory, 1500UL);
    NICORE_COMPARE(config.System.eLogLevel, kipl::logging::Logger::LogMessage);
    NICORE_COMPARE(config.System.bValidateData, false);

    NICORE_COMPARE(config.ProjectionInfo.nDims.size(), 2UL);
    NICORE_COMPARE(config.ProjectionInfo.nDims[0], 2048UL);
    NICORE_COMPARE(config.ProjectionInfo.nDims[1], 2048UL);

    NICORE_COMPARE(config.ProjectionInfo.beamgeometry, config.ProjectionInfo.BeamGeometry_Parallel);
    NICORE_COMPARE(config.ProjectionInfo.fResolution.size(), 2UL);
    NICORE_COMPARE(config.ProjectionInfo.fBinning, 1.0f);
    NICORE_COMPARE(config.ProjectionInfo.nMargin, 2UL);
    NICORE_COMPARE(config.ProjectionInfo.nFirstIndex, 1UL);
    NICORE_COMPARE(config.ProjectionInfo.nLastIndex, 625UL);
    NICORE_COMPARE(config.ProjectionInfo.nProjectionStep, 1UL);
    NICORE_COMPARE(config.ProjectionInfo.nlSkipList.size(), 0UL);
    NICORE_COMPARE(config.ProjectionInfo.skipListMode, ReconConfig::cProjections::SkipMode_None);
    NICORE_COMPARE(config.ProjectionInfo.bRepeatLine, false);
    NICORE_COMPARE(config.ProjectionInfo.scantype, config.ProjectionInfo.SequentialScan);
    NICORE_COMPARE(config.ProjectionInfo.nGoldenStartIdx, 0UL);
    NICORE_COMPARE(config.ProjectionInfo.imagetype, config.ProjectionInfo.ImageType_Projections);
    NICORE_COMPARE(config.ProjectionInfo.fCenter, 1024.0f);
    NICORE_COMPARE(config.ProjectionInfo.fSOD, 100.0f);
    NICORE_COMPARE(config.ProjectionInfo.fSDD, 100.0f);
    NICORE_COMPARE(config.ProjectionInfo.fpPoint.size(), 2UL);

    NICORE_COMPARE(config.ProjectionInfo.bTranslate, false);
    NICORE_COMPARE(config.ProjectionInfo.fTiltAngle, 0.0f);
    NICORE_COMPARE(config.ProjectionInfo.fTiltPivotPosition, 0.0f);
    NICORE_COMPARE(config.ProjectionInfo.bCorrectTilt, false);

    NICORE_COMPARE(config.ProjectionInfo.sFileMask, "proj_####.fits");
    NICORE_COMPARE(config.ProjectionInfo.sPath, "");

    NICORE_COMPARE(config.ProjectionInfo.sReferencePath, "");
    NICORE_COMPARE(config.ProjectionInfo.sOBFileMask, "ob_####.fits");
    NICORE_COMPARE(config.ProjectionInfo.nOBFirstIndex, 1UL);
    NICORE_COMPARE(config.ProjectionInfo.nOBCount, 5UL);
    NICORE_COMPARE(config.ProjectionInfo.sDCFileMask, "dc_####.fits");
    NICORE_COMPARE(config.ProjectionInfo.nDCFirstIndex, 1UL);
    NICORE_COMPARE(config.ProjectionInfo.nDCCount, 5UL);

    NICORE_COMPARE(config.ProjectionInfo.roi.size(), 4UL);
    NICORE_COMPARE(config.ProjectionInfo.roi[0], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.roi[1], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.roi[2], 2047UL);
    NICORE_COMPARE(config.ProjectionInfo.roi[3], 2047UL);

    NICORE_COMPARE(config.ProjectionInfo.projection_roi.size(), 4UL);
    NICORE_COMPARE(config.ProjectionInfo.projection_roi[0], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.projection_roi[1], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.projection_roi[2], 2047UL);
    NICORE_COMPARE(config.ProjectionInfo.projection_roi[3], 2047UL);

    NICORE_COMPARE(config.ProjectionInfo.dose_roi.size(), 4UL);
    NICORE_COMPARE(config.ProjectionInfo.dose_roi[0], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.dose_roi[1], 0UL);
    NICORE_COMPARE(config.ProjectionInfo.dose_roi[2], 10UL);
    NICORE_COMPARE(config.ProjectionInfo.dose_roi[3], 10UL);

    NICORE_COMPARE(config.ProjectionInfo.fScanArc.size(), 2UL);
    NICORE_COMPARE(config.ProjectionInfo.fScanArc[0], 0.0f);
    NICORE_COMPARE(config.ProjectionInfo.fScanArc[1], 360.0f);

    NICORE_COMPARE(config.ProjectionInfo.eFlip, kipl::base::ImageFlipNone);
    NICORE_COMPARE(config.ProjectionInfo.eRotate, kipl::base::ImageRotateNone);

    NICORE_COMPARE(config.ProjectionInfo.eDirection, kipl::base::RotationDirCW);

}

TEST(ReconConfigTests, testConfigCopyConstructor)
{
    ReconConfig config("");

    config.System.nMemory =       15001UL;
    config.System.eLogLevel =     kipl::logging::Logger::LogError;
    config.System.bValidateData =  false;

    config.ProjectionInfo.nDims[0] =           2047UL;
    config.ProjectionInfo.nDims[1] =           2046UL;

    config.ProjectionInfo.beamgeometry =       config.ProjectionInfo.BeamGeometry_Cone;
    config.ProjectionInfo.fResolution = {0.123f,1.23f};
    config.ProjectionInfo.fBinning =           1.0f;
    config.ProjectionInfo.nMargin =            5UL;
    config.ProjectionInfo.nFirstIndex =         3UL;
    config.ProjectionInfo.nLastIndex =         25UL;
    config.ProjectionInfo.nProjectionStep =     3UL;
    config.ProjectionInfo.nlSkipList = {1,2,3};
    config.ProjectionInfo.skipListMode =       ReconConfig::cProjections::SkipMode_Drop;

    config.ProjectionInfo.bRepeatLine =        true;
    config.ProjectionInfo.scantype =           config.ProjectionInfo.GoldenSectionScan;
    config.ProjectionInfo.nGoldenStartIdx =    10UL;
    config.ProjectionInfo.imagetype =          config.ProjectionInfo.ImageType_Sinograms;
    config.ProjectionInfo.fCenter =            10.0f;
    config.ProjectionInfo.fSOD =               10.0f;
    config.ProjectionInfo.fSDD =               1000.0f;
    config.ProjectionInfo.fpPoint = {123.4f, 456.6f};

    config.ProjectionInfo.bTranslate =         true;
    config.ProjectionInfo.fTiltAngle =         0.1f;
    config.ProjectionInfo.fTiltPivotPosition= 1.0f;
    config.ProjectionInfo.bCorrectTilt=       true;

    config.ProjectionInfo.sFileMask =          "projs_###.fits";
    config.ProjectionInfo.sPath =              "./";

    config.ProjectionInfo.sReferencePath =     "/home/";
    config.ProjectionInfo.sOBFileMask =        "obs_###.fits";
    config.ProjectionInfo.nOBFirstIndex =      10UL;
    config.ProjectionInfo.nOBCount =           50UL;
    config.ProjectionInfo.sDCFileMask =        "dcs_##.fits";
    config.ProjectionInfo.nDCFirstIndex =      2UL;
    config.ProjectionInfo.nDCCount =           25UL;

    config.ProjectionInfo.roi[0] =             1UL;
    config.ProjectionInfo.roi[1] =             2UL;
    config.ProjectionInfo.roi[2] =             3UL;
    config.ProjectionInfo.roi[3] =             4UL;

    config.ProjectionInfo.projection_roi[0] =  5UL;
    config.ProjectionInfo.projection_roi[1] =  6UL;
    config.ProjectionInfo.projection_roi[2] =  7UL;
    config.ProjectionInfo.projection_roi[3] =  8UL;

    config.ProjectionInfo.dose_roi[0] =        9UL;
    config.ProjectionInfo.dose_roi[1] =        10UL;
    config.ProjectionInfo.dose_roi[2] =        110UL;
    config.ProjectionInfo.dose_roi[3] =        120UL;

    config.ProjectionInfo.fScanArc[0] =        10.0f;
    config.ProjectionInfo.fScanArc[1] =        36.0f;

    config.ProjectionInfo.eFlip =              kipl::base::ImageFlipVertical;
    config.ProjectionInfo.eRotate =            kipl::base::ImageRotate180;

    config.ProjectionInfo.eDirection =         kipl::base::RotationDirCCW;

    ReconConfig newconfig(config);
    NICORE_COMPARE(newconfig.System.nMemory, config.System.nMemory);
    NICORE_COMPARE(newconfig.System.eLogLevel, config.System.eLogLevel);
    NICORE_COMPARE(newconfig.System.bValidateData, config.System.bValidateData);

    NICORE_COMPARE(newconfig.ProjectionInfo.nDims.size(), config.ProjectionInfo.nDims.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.nDims[0], config.ProjectionInfo.nDims[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDims[1], config.ProjectionInfo.nDims[1]);

    NICORE_COMPARE(newconfig.ProjectionInfo.beamgeometry, config.ProjectionInfo.beamgeometry);
    NICORE_COMPARE(newconfig.ProjectionInfo.fResolution.size(), config.ProjectionInfo.fResolution.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.fBinning, config.ProjectionInfo.fBinning);
    NICORE_COMPARE(newconfig.ProjectionInfo.nMargin, config.ProjectionInfo.nMargin);
    NICORE_COMPARE(newconfig.ProjectionInfo.nFirstIndex, config.ProjectionInfo.nFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nLastIndex, config.ProjectionInfo.nLastIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nProjectionStep, config.ProjectionInfo.nProjectionStep);
    NICORE_COMPARE(newconfig.ProjectionInfo.nlSkipList.size(), config.ProjectionInfo.nlSkipList.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.bRepeatLine, config.ProjectionInfo.bRepeatLine);
    NICORE_COMPARE(newconfig.ProjectionInfo.scantype, config.ProjectionInfo.scantype);
    NICORE_COMPARE(newconfig.ProjectionInfo.nGoldenStartIdx, config.ProjectionInfo.nGoldenStartIdx);
    NICORE_COMPARE(newconfig.ProjectionInfo.imagetype, config.ProjectionInfo.imagetype);
    NICORE_COMPARE(newconfig.ProjectionInfo.fCenter, config.ProjectionInfo.fCenter);
    NICORE_COMPARE(newconfig.ProjectionInfo.fSOD, config.ProjectionInfo.fSOD);
    NICORE_COMPARE(newconfig.ProjectionInfo.fSDD, config.ProjectionInfo.fSDD);
    NICORE_COMPARE(newconfig.ProjectionInfo.fpPoint.size(), config.ProjectionInfo.fpPoint.size());

    NICORE_COMPARE(newconfig.ProjectionInfo.bTranslate, config.ProjectionInfo.bTranslate);
    NICORE_COMPARE(newconfig.ProjectionInfo.fTiltAngle, config.ProjectionInfo.fTiltAngle);
    NICORE_COMPARE(newconfig.ProjectionInfo.fTiltPivotPosition, config.ProjectionInfo.fTiltPivotPosition);
    NICORE_COMPARE(newconfig.ProjectionInfo.bCorrectTilt, config.ProjectionInfo.bCorrectTilt);

    NICORE_COMPARE(newconfig.ProjectionInfo.sFileMask, config.ProjectionInfo.sFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.sPath, config.ProjectionInfo.sPath);

    NICORE_COMPARE(newconfig.ProjectionInfo.sReferencePath, config.ProjectionInfo.sReferencePath);
    NICORE_COMPARE(newconfig.ProjectionInfo.sOBFileMask, config.ProjectionInfo.sOBFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.nOBFirstIndex, config.ProjectionInfo.nOBFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nOBCount, config.ProjectionInfo.nOBCount);
    NICORE_COMPARE(newconfig.ProjectionInfo.sDCFileMask, config.ProjectionInfo.sDCFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDCFirstIndex, config.ProjectionInfo.nDCFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDCCount, config.ProjectionInfo.nDCCount);

    NICORE_COMPARE(newconfig.ProjectionInfo.roi.size(), config.ProjectionInfo.roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[0], config.ProjectionInfo.roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[1], config.ProjectionInfo.roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[2], config.ProjectionInfo.roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[3], config.ProjectionInfo.roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi.size(), config.ProjectionInfo.projection_roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[0], config.ProjectionInfo.projection_roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[1], config.ProjectionInfo.projection_roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[2], config.ProjectionInfo.projection_roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[3], config.ProjectionInfo.projection_roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi.size(), config.ProjectionInfo.dose_roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[0], config.ProjectionInfo.dose_roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[1], config.ProjectionInfo.dose_roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[2], config.ProjectionInfo.dose_roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[3], config.ProjectionInfo.dose_roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc.size(), config.ProjectionInfo.fScanArc.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc[0], config.ProjectionInfo.fScanArc[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc[1], config.ProjectionInfo.fScanArc[1]);

    NICORE_COMPARE(newconfig.ProjectionInfo.eFlip, config.ProjectionInfo.eFlip);
    NICORE_COMPARE(newconfig.ProjectionInfo.eRotate, config.ProjectionInfo.eRotate);

    NICORE_COMPARE(newconfig.ProjectionInfo.eDirection, config.ProjectionInfo.eDirection);
    NICORE_COMPARE(newconfig.ProjectionInfo.skipListMode, config.ProjectionInfo.skipListMode);

}

TEST(ReconConfigTests, testConfigAssignment)
{
    ReconConfig config("");

    config.System.nMemory =       15001UL;
    config.System.eLogLevel =     kipl::logging::Logger::LogError;
    config.System.bValidateData =  false;

    config.ProjectionInfo.nDims[0] =           2047UL;
    config.ProjectionInfo.nDims[1] =           2046UL;

    config.ProjectionInfo.beamgeometry =       config.ProjectionInfo.BeamGeometry_Cone;
    config.ProjectionInfo.fResolution = {0.123f,1.23f};
    config.ProjectionInfo.fBinning =           1.0f;
    config.ProjectionInfo.nMargin =            5UL;
    config.ProjectionInfo.nFirstIndex =         3UL;
    config.ProjectionInfo.nLastIndex =         25UL;
    config.ProjectionInfo.nProjectionStep =     3UL;
    config.ProjectionInfo.nlSkipList = {1,2,3};

    config.ProjectionInfo.bRepeatLine =        true;
    config.ProjectionInfo.scantype =           config.ProjectionInfo.GoldenSectionScan;
    config.ProjectionInfo.nGoldenStartIdx =    10UL;
    config.ProjectionInfo.imagetype =          config.ProjectionInfo.ImageType_Sinograms;
    config.ProjectionInfo.fCenter =            10.0f;
    config.ProjectionInfo.fSOD =               10.0f;
    config.ProjectionInfo.fSDD =               1000.0f;
    config.ProjectionInfo.fpPoint = {123.4f, 456.6f};

    config.ProjectionInfo.bTranslate =         true;
    config.ProjectionInfo.fTiltAngle =         0.1f;
    config.ProjectionInfo.fTiltPivotPosition = 1.0f;
    config.ProjectionInfo.bCorrectTilt =       true;
    config.ProjectionInfo.skipListMode =       ReconConfig::cProjections::SkipMode_Drop; 

    config.ProjectionInfo.sFileMask =          "projs_###.fits";
    config.ProjectionInfo.sPath =              "./";

    config.ProjectionInfo.sReferencePath =     "/home/";
    config.ProjectionInfo.sOBFileMask =        "obs_###.fits";
    config.ProjectionInfo.nOBFirstIndex =      10UL;
    config.ProjectionInfo.nOBCount =           50UL;
    config.ProjectionInfo.sDCFileMask =        "dcs_##.fits";
    config.ProjectionInfo.nDCFirstIndex =      2UL;
    config.ProjectionInfo.nDCCount =           25UL;

    config.ProjectionInfo.roi[0] =             1UL;
    config.ProjectionInfo.roi[1] =             2UL;
    config.ProjectionInfo.roi[2] =             3UL;
    config.ProjectionInfo.roi[3] =             4UL;

    config.ProjectionInfo.projection_roi[0] =  5UL;
    config.ProjectionInfo.projection_roi[1] =  6UL;
    config.ProjectionInfo.projection_roi[2] =  7UL;
    config.ProjectionInfo.projection_roi[3] =  8UL;

    config.ProjectionInfo.dose_roi[0] =        9UL;
    config.ProjectionInfo.dose_roi[1] =        10UL;
    config.ProjectionInfo.dose_roi[2] =        110UL;
    config.ProjectionInfo.dose_roi[3] =        120UL;

    config.ProjectionInfo.fScanArc[0] =        10.0f;
    config.ProjectionInfo.fScanArc[1] =        36.0f;

    config.ProjectionInfo.eFlip =              kipl::base::ImageFlipVertical;
    config.ProjectionInfo.eRotate =            kipl::base::ImageRotate180;

    config.ProjectionInfo.eDirection =         kipl::base::RotationDirCCW;

    ReconConfig newconfig(config);
    NICORE_COMPARE(newconfig.System.nMemory, config.System.nMemory);
    NICORE_COMPARE(newconfig.System.eLogLevel, config.System.eLogLevel);
    NICORE_COMPARE(newconfig.System.bValidateData, config.System.bValidateData);

    NICORE_COMPARE(newconfig.ProjectionInfo.nDims.size(), config.ProjectionInfo.nDims.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.nDims[0], config.ProjectionInfo.nDims[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDims[1], config.ProjectionInfo.nDims[1]);

    NICORE_COMPARE(newconfig.ProjectionInfo.beamgeometry, config.ProjectionInfo.beamgeometry);
    NICORE_COMPARE(newconfig.ProjectionInfo.fResolution.size(), config.ProjectionInfo.fResolution.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.fBinning, config.ProjectionInfo.fBinning);
    NICORE_COMPARE(newconfig.ProjectionInfo.nMargin, config.ProjectionInfo.nMargin);
    NICORE_COMPARE(newconfig.ProjectionInfo.nFirstIndex, config.ProjectionInfo.nFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nLastIndex, config.ProjectionInfo.nLastIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nProjectionStep, config.ProjectionInfo.nProjectionStep);
    NICORE_COMPARE(newconfig.ProjectionInfo.nlSkipList.size(), config.ProjectionInfo.nlSkipList.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.bRepeatLine, config.ProjectionInfo.bRepeatLine);
    NICORE_COMPARE(newconfig.ProjectionInfo.scantype, config.ProjectionInfo.scantype);
    NICORE_COMPARE(newconfig.ProjectionInfo.nGoldenStartIdx, config.ProjectionInfo.nGoldenStartIdx);
    NICORE_COMPARE(newconfig.ProjectionInfo.imagetype, config.ProjectionInfo.imagetype);
    NICORE_COMPARE(newconfig.ProjectionInfo.fCenter, config.ProjectionInfo.fCenter);
    NICORE_COMPARE(newconfig.ProjectionInfo.fSOD, config.ProjectionInfo.fSOD);
    NICORE_COMPARE(newconfig.ProjectionInfo.fSDD, config.ProjectionInfo.fSDD);
    NICORE_COMPARE(newconfig.ProjectionInfo.fpPoint.size(), config.ProjectionInfo.fpPoint.size());

    NICORE_COMPARE(newconfig.ProjectionInfo.bTranslate, config.ProjectionInfo.bTranslate);
    NICORE_COMPARE(newconfig.ProjectionInfo.fTiltAngle, config.ProjectionInfo.fTiltAngle);
    NICORE_COMPARE(newconfig.ProjectionInfo.fTiltPivotPosition, config.ProjectionInfo.fTiltPivotPosition);
    NICORE_COMPARE(newconfig.ProjectionInfo.bCorrectTilt, config.ProjectionInfo.bCorrectTilt);

    NICORE_COMPARE(newconfig.ProjectionInfo.sFileMask, config.ProjectionInfo.sFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.sPath, config.ProjectionInfo.sPath);

    NICORE_COMPARE(newconfig.ProjectionInfo.sReferencePath, config.ProjectionInfo.sReferencePath);
    NICORE_COMPARE(newconfig.ProjectionInfo.sOBFileMask, config.ProjectionInfo.sOBFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.nOBFirstIndex, config.ProjectionInfo.nOBFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nOBCount, config.ProjectionInfo.nOBCount);
    NICORE_COMPARE(newconfig.ProjectionInfo.sDCFileMask, config.ProjectionInfo.sDCFileMask);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDCFirstIndex, config.ProjectionInfo.nDCFirstIndex);
    NICORE_COMPARE(newconfig.ProjectionInfo.nDCCount, config.ProjectionInfo.nDCCount);

    NICORE_COMPARE(newconfig.ProjectionInfo.roi.size(), config.ProjectionInfo.roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[0], config.ProjectionInfo.roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[1], config.ProjectionInfo.roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[2], config.ProjectionInfo.roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.roi[3], config.ProjectionInfo.roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi.size(), config.ProjectionInfo.projection_roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[0], config.ProjectionInfo.projection_roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[1], config.ProjectionInfo.projection_roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[2], config.ProjectionInfo.projection_roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.projection_roi[3], config.ProjectionInfo.projection_roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi.size(), config.ProjectionInfo.dose_roi.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[0], config.ProjectionInfo.dose_roi[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[1], config.ProjectionInfo.dose_roi[1]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[2], config.ProjectionInfo.dose_roi[2]);
    NICORE_COMPARE(newconfig.ProjectionInfo.dose_roi[3], config.ProjectionInfo.dose_roi[3]);

    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc.size(), config.ProjectionInfo.fScanArc.size());
    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc[0], config.ProjectionInfo.fScanArc[0]);
    NICORE_COMPARE(newconfig.ProjectionInfo.fScanArc[1], config.ProjectionInfo.fScanArc[1]);

    NICORE_COMPARE(newconfig.ProjectionInfo.eFlip, config.ProjectionInfo.eFlip);
    NICORE_COMPARE(newconfig.ProjectionInfo.eRotate, config.ProjectionInfo.eRotate);

    NICORE_COMPARE(newconfig.ProjectionInfo.eDirection, config.ProjectionInfo.eDirection);
}

// ConfigBase::ConfigChanged with ReconConfig's WriteXML (moved from core/modules/UnitTests/tModuleConfig, which
// tests ConfigBase with its own DummyConfig since 2026-12)
TEST(ReconConfigTests, testConfigChanged)
{
    ReconConfig a(""),b("");
    std::list<std::string> freelist;

    ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Same config failed";

    b.ProjectionInfo.fCenter=1234.0f;
    ASSERT_TRUE(a.ConfigChanged(b,freelist) == true) << "One parameter changed failed";

    freelist.push_back("center");
    ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "One parameter in the free list changed";

    freelist.push_back("correcttilt");
    ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Two parameters in the free list one changed";

    b.ProjectionInfo.bCorrectTilt=true;
    ASSERT_TRUE(a.ConfigChanged(b,freelist) == false) << "Two parameters in the free list both changed";

    b.ProjectionInfo.dose_roi[2]=1234;
    ASSERT_TRUE(a.ConfigChanged(b,freelist) == true) << "Two parameters in the free list, three changed";

    ReconConfig c(""),d("");
    ASSERT_TRUE(c.ConfigChanged(d,freelist) == false) << "Two parameters in the free list, same config";
}

namespace {
/// The module names in the file are found again only with the path of an installed program
#if defined(_WIN32)
const std::string applicationPath = "C:\\MuhRec\\";
#elif defined(__APPLE__)
const std::string applicationPath = "/opt/MuhRec/MacOS/";
#else
const std::string applicationPath = "/opt/MuhRec/bin/";
#endif

/// Writes the configuration to a file and reads it back
ReconConfig writeAndRead(ReconConfig &config, const std::string &fileName)
{
    std::ofstream(fileName) << config.WriteXML();
    ReconConfig result(applicationPath);
    result.LoadConfigFile(fileName,"reconstructor");
    std::filesystem::remove(fileName);
    return result;
}
}

// All settings are different from the defaults. They are written to the file and read back.
TEST(ReconConfigTests, testXMLRoundTrip)
{
    ReconConfig config(applicationPath);
    config.UserInformation.sOperator      = "An operator";
    config.UserInformation.sInstrument    = "An instrument";
    config.UserInformation.sProjectNumber = "P12345";
    config.UserInformation.sSample        = "A sample";
    config.UserInformation.sComment       = "A comment";
    config.UserInformation.sDate          = "2027-01-01";
    config.UserInformation.sVersion       = "4.7.0";

    config.System.nMemory       = 1234UL;
    config.System.eLogLevel     = kipl::logging::Logger::LogWarning;
    config.System.bValidateData = true;
    config.System.nMaxThreads   = 1;

    auto &info = config.ProjectionInfo;
    info.nDims              = {1111UL,1222UL};
    info.beamgeometry       = ReconConfig::cProjections::BeamGeometry_Cone;
    info.fResolution        = {0.123f,0.234f};
    info.fBinning           = 2.0f;
    info.nMargin            = 7UL;
    info.nFirstIndex        = 11UL;
    info.nLastIndex         = 222UL;
    info.nProjectionStep    = 3UL;
    info.nRepeatedView      = 2UL;
    info.averageMethod      = ImagingAlgorithms::eAverageImageMethod::Average;
    info.skipListMode       = ReconConfig::cProjections::SkipMode_Drop;
    info.nlSkipList         = {12UL,15UL,16UL};
    info.bRepeatLine        = true;
    info.scantype           = ReconConfig::cProjections::GoldenSectionScan;
    info.nGoldenStartIdx    = 4UL;
    info.imagetype          = ReconConfig::cProjections::ImageType_Proj_RepeatSinogram;
    info.fCenter            = 1023.456f;
    info.fSOD               = 123.0f;
    info.fSDD               = 456.0f;
    info.fpPoint            = {512.5f,513.5f};
    info.bTranslate         = true;
    info.fTiltAngle         = 0.125f;
    info.fTiltPivotPosition = 321.0f;
    info.bCorrectTilt       = true;
    info.sFileMask          = "data_####.tif";
    info.sPath              = "projections/";
    info.sReferencePath     = "references/";
    info.sOBFileMask        = "open_####.tif";
    info.nOBFirstIndex      = 2UL;
    info.nOBCount           = 6UL;
    info.sDCFileMask        = "dark_####.tif";
    info.nDCFirstIndex      = 3UL;
    info.nDCCount           = 7UL;
    info.roi                = {1UL,2UL,1003UL,1004UL};
    info.projection_roi     = {5UL,6UL,1007UL,1008UL};
    info.dose_roi           = {9UL,10UL,111UL,112UL};
    info.fScanArc           = {10.0f,190.0f};
    info.eFlip              = kipl::base::ImageFlipHorizontal;
    info.eRotate            = kipl::base::ImageRotate90;
    info.eDirection         = kipl::base::RotationDirCCW;

    auto &matrix = config.MatrixInfo;
    matrix.nDims               = {100UL,200UL,300UL};
    matrix.fRotation           = 12.5f;
    matrix.sDestinationPath    = "slices/";
    matrix.bAutomaticSerialize = false;
    matrix.sFileMask           = "result_####.tif";
    matrix.nFirstIndex         = 8UL;
    matrix.fGrayInterval       = {-0.5f,2.5f};
    matrix.bUseROI             = true;
    matrix.roi                 = {10UL,20UL,90UL,180UL};
    matrix.voi                 = {1UL,2UL,3UL,4UL,5UL,6UL};
    matrix.FileType            = kipl::io::TIFFfloat;
    matrix.fVoxelSize          = {0.1f,0.2f,0.3f};

    ModuleConfig module(applicationPath,"Preprocessors");
    module.m_sSharedObject = "StdPreprocModules";
    module.m_sModule       = "FullLogNorm";
    module.m_bActive       = false;
    module.parameters      = {{"first","1"},{"second","2 3"}};
    config.modules.push_back(module);
    config.backprojector.m_sSharedObject = "StdBackProjectors";
    config.backprojector.m_sModule       = "MultiProjBP";
    config.backprojector.parameters      = {{"SliceBlock","100"}};

    ReconConfig defaults(""), result = writeAndRead(config,"testXMLRoundTrip.xml");

    // Line by line: one setting each
    std::istringstream expected(config.WriteXML()), actual(result.WriteXML()), unset(defaults.ProjectionInfo.WriteXML()+defaults.MatrixInfo.WriteXML());
    std::string expectedLine, actualLine;
    std::set<std::string> defaultLines;
    auto trim = [](const std::string &line) { const auto pos = line.find_first_not_of(' '); return pos==std::string::npos ? "" : line.substr(pos); };
    while (std::getline(unset,expectedLine))
        if (expectedLine.find("</")!=std::string::npos && expectedLine.find("</projections>")==std::string::npos && expectedLine.find("</matrix>")==std::string::npos)
            defaultLines.insert(trim(expectedLine));
    while (std::getline(expected,expectedLine))
    {
        ASSERT_TRUE(static_cast<bool>(std::getline(actual,actualLine))) << expectedLine;
        EXPECT_EQ(actualLine,expectedLine);
        EXPECT_EQ(defaultLines.count(trim(expectedLine)),0UL) << "not tested, it has the default value: " << expectedLine;
    }
    EXPECT_FALSE(static_cast<bool>(std::getline(actual,actualLine))) << actualLine;

    // The file has enough digits
    EXPECT_EQ(result.ProjectionInfo.fCenter,info.fCenter);
}

// Empty texts and texts with characters that have a meaning in XML
TEST(ReconConfigTests, testXMLTexts)
{
    for (const std::string text : {"","/data/lead & steel/d<5 mm_####.tif"})
    {
        ReconConfig config("");
        for (auto value : {&config.ProjectionInfo.sPath,&config.ProjectionInfo.sFileMask,&config.ProjectionInfo.sReferencePath,
                           &config.ProjectionInfo.sOBFileMask,&config.ProjectionInfo.sDCFileMask,
                           &config.MatrixInfo.sDestinationPath,&config.MatrixInfo.sFileMask})
            *value = text;
        const auto result = writeAndRead(config,"testXMLTexts.xml");
        EXPECT_EQ(result.ProjectionInfo.sPath,text);
        EXPECT_EQ(result.ProjectionInfo.sFileMask,text);
        EXPECT_EQ(result.ProjectionInfo.sReferencePath,text);
        EXPECT_EQ(result.ProjectionInfo.sOBFileMask,text);
        EXPECT_EQ(result.ProjectionInfo.sDCFileMask,text);
        EXPECT_EQ(result.MatrixInfo.sDestinationPath,text);
        EXPECT_EQ(result.MatrixInfo.sFileMask,text);
    }
}

// Numbers are read back exactly, and numbers with few digits are written with few digits
TEST(ReconConfigTests, testXMLNumbers)
{
    for (float value : {0.1f,1023.456f,-0.0123456789f,1.0f/3.0f,2047.9999f,1.0e-7f})
    {
        ReconConfig config("");
        config.ProjectionInfo.fCenter     = value;
        config.ProjectionInfo.fResolution = {value,2.0f*value};
        config.MatrixInfo.fGrayInterval   = {value,3.0f*value};
        const auto result = writeAndRead(config,"testXMLNumbers.xml");
        EXPECT_EQ(result.ProjectionInfo.fCenter,value);
        EXPECT_EQ(result.ProjectionInfo.fResolution,config.ProjectionInfo.fResolution);
        EXPECT_EQ(result.MatrixInfo.fGrayInterval,config.MatrixInfo.fGrayInterval);
    }
    ReconConfig config("");
    config.ProjectionInfo.fCenter = 0.1f;
    EXPECT_NE(config.WriteXML().find("<center>0.1</center>"),std::string::npos);
}

TEST(ReconConfigTests, testXMLWrongFiles)
{
    ReconConfig config("");
    EXPECT_THROW(config.LoadConfigFile("testXMLNoSuchFile.xml","reconstructor"),ModuleException);

    const std::string otherProgram = "testXMLWrongFiles_program.xml", halfFile = "testXMLWrongFiles_half.xml";
    const std::string complete     = config.WriteXML();
    std::ofstream(otherProgram) << "<kiptool>\n</kiptool>\n";
    std::ofstream(halfFile)     << complete.substr(0UL,complete.size()/2UL);
    EXPECT_THROW(config.LoadConfigFile(otherProgram,"reconstructor"),ModuleException);
    EXPECT_THROW(config.LoadConfigFile(halfFile,"reconstructor"),std::exception);

    // NICoreLib up to 4.8.0 does not close the files after an exception, Windows does not delete open files
    std::error_code ignored;
    std::filesystem::remove(otherProgram,ignored);
    std::filesystem::remove(halfFile,ignored);
}
