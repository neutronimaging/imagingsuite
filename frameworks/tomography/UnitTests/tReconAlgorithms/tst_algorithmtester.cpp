#include <nicore_test.h>

#include <list>


#include <base/timage.h>
#include <io/io_tiff.h>

#include <basicforwardprojector.h>
#include <nnforwardprojector.h>
#include <linearforwardprojector.h>

TEST(AlgorithmTesterTest, testNN)
{
    // GTEST_SKIP() << "Under development";
//     list<float> angles;
//     int N=360;

//     float dt=360.0f/N;
//     for (int i=0; i<N; i++)
//         angles.push_back(i*dt);

//    // BasicForwardProjector bfp;
//     NNForwardProjector nnfp;
//     kipl::base::TImage<float,2> slice;
//     kipl::base::TImage<float,2> proj;

//     kipl::io::ReadTIFF(slice,"../../data/simple_sample.tif");
//     nnfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultNN_simplesample.tif",kipl::base::Float32);

//     kipl::io::ReadTIFF(slice,"../../data/disk256.tif");
//     nnfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultNN_disk256.tif",kipl::base::Float32);

//     kipl::io::ReadTIFF(slice,"../../data/twodisks256.tif");
//     nnfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultNN_twodisks256.tif",kipl::base::Float32);

  //  ASSERT_TRUE(true) << "Failure";
}

TEST(AlgorithmTesterTest, testLinearFwd)
{
//     GTEST_SKIP() << "Under development";
//     list<float> angles;
//     int N=360;

//     float dt=360.0f/N;
//     for (int i=0; i<N; i++)
//         angles.push_back(i*dt);

//    // BasicForwardProjector bfp;
//     LinearForwardProjector linfp;
//     kipl::base::TImage<float,2> slice;
//     kipl::base::TImage<float,2> proj;

//     kipl::io::ReadTIFF(slice,"../../data/simple_sample.tif");
//     linfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultLin_simplesample.tif",kipl::base::Float32);

//     kipl::io::ReadTIFF(slice,"../../data/disk256.tif");
//     linfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultLin_disk256.tif",kipl::base::Float32);

//     kipl::io::ReadTIFF(slice,"../../data/twodisks256.tif");
//     linfp.project(slice,angles,proj);
//     ASSERT_TRUE(angles.size()==proj.Size(1));
//     kipl::io::WriteTIFF(proj,"resultLin_twodisks256.tif",kipl::base::Float32);

  //  ASSERT_TRUE(true) << "Failure";
}
