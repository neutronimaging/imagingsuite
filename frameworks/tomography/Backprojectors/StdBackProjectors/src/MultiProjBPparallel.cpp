//<LICENSE>

#include "../include/MultiProjBPparallel.h"
#include "../include/ReconException.h"
#include <base/timage.h>
#include <base/tpermuteimage.h>
#include <math/mathconstants.h>
#include <math/mathfunctions.h>
#include <vector>
#include <sstream>
#include <string>
#include <iostream>

#include <cmath>
#include <functional>
#include <thread>

#ifdef __aarch64__
    #pragma clang diagnostic push
	#pragma clang diagnostic ignored "-Wold-style-cast"
	#pragma clang diagnostic ignored "-Wcast-align"
	#pragma clang diagnostic ignored "-Wpedantic"
	#pragma clang diagnostic ignored "-W#warnings"
		#include <sse2neon/sse2neon.h>
	#pragma clang diagnostic pop
#else
    #include <xmmintrin.h>
    #include <emmintrin.h>
#endif

MultiProjectionBPparallel::MultiProjectionBPparallel(kipl::interactors::InteractionBase *interactor) :
	StdBackProjectorBase("Multi projection BP parallel",StdBackProjectorBase::MatrixZXY, interactor)
{
    publications.push_back(Publication(std::vector<std::string>({"A.P. Kaestner"}),
                                       "MuhRec - a new tomography reconstructor",
                                       "Nuclear Instruments and Methods Section A",
                                       2011,
                                       651,
                                       1,
                                       "156-160",
                                       "10.1016/j.nima.2011.01.129"));
}

MultiProjectionBPparallel::~MultiProjectionBPparallel(void)
{
}

 
void MultiProjectionBPparallel::BackProject()
{
    std::stringstream msg;

    msg.str("");
    msg<<"Tilting axis by "<<mConfig.ProjectionInfo.fTiltAngle<<" degrees at "<<mConfig.ProjectionInfo.roi[1];
    logger(kipl::logging::Logger::LogVerbose,msg.str());

    std::vector<std::thread> threads;

#ifdef LOADBALANCEDBLOCKS
    for (auto const & block : lineBlocks)
    {   // spawn threads
        threads.push_back(std::thread([=, this] { BackProjectLines(block.first,block.second); }));
    }
#else
    const int SizeY      = mask.size();	   // The mask size is used since there may be less elements per row than the matrix size.

    int nThreads = std::min(nMaxThreads,SizeY);
    int blockSize  = SizeY / nThreads;
    int blockRest = SizeY % nThreads;

    int begin = 1; // Lines are counted from 1 in BackProjectLines, end is the line after the last one
    int end   = begin + blockSize + (blockRest>0 ? 1 :0) ;

    for (int i = 0; i < nThreads; ++i)
    {   // spawn threads

        threads.push_back(std::thread([=, this] { BackProjectLines(begin,end); }));

        --blockRest;
        begin  = end;
        end   += blockSize + (blockRest>0 ? 1 :0) ;
    }
#endif

    // call join() on each thread in turn
    for_each(threads.begin(), threads.end(),
        std::mem_fn(&std::thread::join));


}

void MultiProjectionBPparallel::BackProjectLines(int first, int last)
{
    const size_t SizeZ         = volume.Size(0)/4; // Already adjusted to be a multiple of 4
    const size_t SizeV4		   = projections.Size(0)/4;
    const int SizeUm2	   	   = static_cast<int>(SizeU-2);

    __m128 column[2048];
    __m128 a,b;
    float fPosU=0.0f;
    std::vector<float> fLocalStartUp(nProjCounter,0.0f);

    // This back projection is made for pillars in z
    if (mConfig.ProjectionInfo.bCorrectTilt)
    {
        const float centeroffset = (mConfig.ProjectionInfo.roi[1]-mConfig.ProjectionInfo.fTiltPivotPosition)
                                        *tan(mConfig.ProjectionInfo.fTiltAngle*fPi/180);

        const float centerinc    = 4*tan(mConfig.ProjectionInfo.fTiltAngle*fPi/180); // The SSE requires increments of 4

        for (int y=first; y<last; y++)
        {
            const size_t cfStartX = mask[y-1].first;
            const size_t cfStopX  = mask[y-1].second;

            for (size_t i=0; i<nProjCounter; i++)
            {
                fLocalStartUp[i]=fStartU[i] + fCos[i]*y-centeroffset;
            }
            
            for (size_t x=cfStartX+1; x<=cfStopX; x++)
            {
                memcpy(column,volume.GetLinePtr(x-1,y-1),SizeZ*sizeof(__m128)); // Must be memcpy due to different data types

                for (size_t i=0; i<nProjCounter; i++)
                {
                    fPosU  = fLocalStartUp[i]-fSin[i]*x;
                    int nPosU=static_cast<int>(fPosU);				// Compute position


                    if ((nPosU<0) || ((SizeUm2)<nPosU))
                    {
                        continue;
                    }

                    __m128 * ProjColumnA = reinterpret_cast<__m128 *>(projections.GetLinePtr(nPosU, i));
                    __m128 * ProjColumnB = ProjColumnA+SizeV4;

                    __m128 sum=_mm_set_ps1(0.0f);
                    for (size_t z=0; z<SizeZ; z++)	// Back-project on z
                    {
                        float fpz=fPosU-z*centerinc;
                        nPosU = static_cast<int>(fpz);	
                        const float interpB = abs(fpz-nPosU);			// Interpolation weight right
                        const float interpA = 1.0f-interpB;				// Interpolation weight left

                        __m128 w0_128=_mm_set_ps1(interpA);				// Interpolation weight right
                        __m128 w1_128=_mm_set_ps1(interpB);				// Interpolation weight left

                        a   = _mm_mul_ps(ProjColumnA[z],w0_128);
                        b   = _mm_mul_ps(ProjColumnB[z],w1_128);
                        sum = _mm_add_ps(a,b);
                        column[z]=_mm_add_ps(column[z],sum);

                        fPosU-=centerinc; // <<<<< Is this needed?
                    }
                }
                memcpy(volume.GetLinePtr(x-1,y-1),column,SizeZ*sizeof(__m128)); // Must be memcpy due to different data types
            }
        }
    }
    else
    {
        for (int y=first; y<last; y++)
        {
            const size_t cfStartX = mask[y-1].first;
            const size_t cfStopX  = mask[y-1].second;

            for (size_t i=0; i<nProjCounter; i++)
            {
                fLocalStartUp[i]=fStartU[i] + fCos[i]*y;
            }

            for (size_t x=cfStartX+1; x<=cfStopX; x++)
            {
                memcpy(column,volume.GetLinePtr(x-1,y-1),SizeZ*sizeof(__m128)); // Must be memcpy due to different data types

                for (size_t i=0; i<nProjCounter; i++)
                {
                    fPosU  = fLocalStartUp[i]-fSin[i]*x;
                    int nPosU=static_cast<int>(fPosU);				// Compute position

                    if ((nPosU<0) || ((SizeUm2)<nPosU))
                    {
                        continue;
                    }

                    __m128 * ProjColumnA = reinterpret_cast<__m128 *>(projections.GetLinePtr(nPosU, i));
                    __m128 * ProjColumnB = ProjColumnA+SizeV4;

                    const float interpB = abs(fPosU-nPosU);			    // Interpolation weight right
                    const float interpA = 1.0f-interpB;				// Interpolation weight left

                    __m128 w0_128=_mm_set_ps1(interpA);				// Interpolation weight right
                    __m128 w1_128=_mm_set_ps1(interpB);				// Interpolation weight left
                    __m128 sum=_mm_set_ps1(0.0f);
                    for (size_t z=0; z<SizeZ; z++)	// Back-project on z
                    {
                        a=_mm_mul_ps(ProjColumnA[z],w0_128);
                        b=_mm_mul_ps(ProjColumnB[z],w1_128);
                        sum=_mm_add_ps(a,b);
                        column[z]=_mm_add_ps(column[z],sum);
                    }
                }
                memcpy(volume.GetLinePtr(x-1,y-1),column,SizeZ*sizeof(__m128)); // Must be memcpy due to different data types

            }
        }
    }
}

