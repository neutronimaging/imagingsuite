#include "../include/sortspotclean.h"
#include "../include/ImagingException.h"

#include <algorithms/sortalg.h>
#include <algorithms/listmorphology.h>
#include <base/tsubimage.h>
#include <base/kiplenums.h>
#include <base/textractor.h>
#include <math/linfit.h>
#include <math/statistics.h>
#include <morphology/repairhole.h>
#include <segmentation/thresholds.h>

#include <cmath>
#include <exception>
#include <iostream>
#include <limits>
#include <mutex>

namespace {

/// Patch size for an image; an image smaller than the patch in one direction is one patch wide there.
std::vector<size_t> fitPatchSize(const std::vector<size_t> &dims, size_t patchSize)
{
    return {std::min(patchSize,dims[0]), std::min(patchSize,dims[1])};
}

/// Replaces inf and NaN by the largest finite value, as MorphSpotClean does.
void replaceInfNaN(kipl::base::TImage<float,2> &img)
{
    float maxval = -std::numeric_limits<float>::max();
    std::vector<size_t> badList;

    for (size_t i=0UL; i<img.Size(); ++i)
    {
        if (std::isfinite(img[i]))
            maxval = std::max(maxval,img[i]);
        else
            badList.push_back(i);
    }

    for (const auto &idx : badList)
        img[idx] = maxval;
}

/// Keeps the first exception thrown in the tasks of a thread pool. An exception that leaves a task terminates the program.
class TaskExceptions
{
public:
    template <typename F>
    void run(F &&f) noexcept
    {
        try {
            f();
        }
        catch (...) {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (!m_first)
                m_first = std::current_exception();
        }
    }

    /// Call when all tasks are finished
    void rethrow()
    {
        if (m_first)
            std::rethrow_exception(m_first);
    }
private:
    std::mutex m_mutex;
    std::exception_ptr m_first;
};

}

namespace ImagingAlgorithms {

SortSpotClean::SortSpotClean(bool processPatches, size_t patchSize, bool useThreads, kipl::interactors::InteractionBase *interactor) :
    m_logger("SortSpotClean"),
    m_bUseThreading(useThreads),
    m_nNumberOfThreads(0),
    m_threadPool(nullptr),
    m_processPatches(processPatches),
    m_patchSize(patchSize),
    m_bClamp(false),
    m_clampLimits({0.0f, 0.0f}),
    m_bCleanInfNan(false),
    m_connectivity(kipl::base::eConnectivity::conn8),
    m_nCounter(0),
    m_interactor(interactor)    
{
    useThreading(useThreads);
}

SortSpotClean::~SortSpotClean()
{
    delete m_threadPool;
    m_threadPool = nullptr;
}

void SortSpotClean::process(kipl::base::TImage<float,2>& image, 
    float quantile, 
    float threshold, 
    eSortSpotQuantile method,
    eSortSpotThresholdMethod thresholdMethod,
    kipl::base::eConnectivity dilation)
{
    conditionImage(image);

    if (m_processPatches)
    {  
        if (m_bUseThreading && m_threadPool!=nullptr) {
            m_logger.message("Processing 2D image in multi-threaded mode with patch-wise processing.");
            process2D_parallel(image, quantile, threshold, method, thresholdMethod, dilation);
        }
        else {
            m_logger.message("Processing 2D image in single-threaded mode with patch-wise processing.");
            process2D_single(image, quantile, threshold, method, thresholdMethod, dilation);
        }       
    }
    else {
        m_logger.message("Processing entire 2D image in a single-threaded manner.");
        findAndCleanSpots(image, threshold, quantile, method, thresholdMethod, dilation);
    }
}

void SortSpotClean::process(kipl::base::TImage<float,3>& image, 
    float quantile, 
    float threshold, 
    eSortSpotQuantile method,
    eSortSpotThresholdMethod thresholdMethod,
    kipl::base::eConnectivity dilation)
{
    std::ostringstream msg;
    m_nCounter = 0;
    if (m_bUseThreading && m_threadPool!=nullptr) 
    {
        auto pImage  = &image;
        TaskExceptions exceptions;
        auto pExceptions = &exceptions;
        msg<<"Processing 3D image in multi-threaded mode with patch-wise processing. Image size: "<<image.Size(0)<<"x"<<image.Size(1)<<"x"<<image.Size(2);
        m_logger.message(msg.str());
        for (size_t z=0; z<image.Size(2); ++z) 
        {
            m_threadPool->enqueue([this, pImage, pExceptions, threshold, quantile, method, thresholdMethod,dilation, z]() 
            {
                pExceptions->run([&]()
                {
                    ++m_nCounter;
                    updateStatus(static_cast<float>(m_nCounter)/static_cast<float>(pImage->Size(2)),"SortSpotClean");
                
                    kipl::base::TImage<float,2> slice = kipl::base::ExtractSlice(*pImage, z, kipl::base::eImagePlanes::ImagePlaneXY);
                    std::ostringstream msg;
                    msg<<"Processing slice "<<z<<" of "<<pImage->Size(2);
                    m_logger.message(msg.str());
                    this->conditionImage(slice);
                    this->process2D_single(slice, quantile, threshold, method, thresholdMethod, dilation);
                    
                    kipl::base::InsertSlice(slice, *pImage, z, kipl::base::eImagePlanes::ImagePlaneXY);
                });
            });
        }

        m_threadPool->barrier();
        exceptions.rethrow();
    }
    else 
    {
        m_logger.message("Processing 3D image in single-threaded mode with patch-wise processing.");
        for (size_t z=0; z<image.Size(2); ++z) 
        {
            ++m_nCounter;
            updateStatus(static_cast<float>(m_nCounter)/static_cast<float>(image.Size(2)),"SortSpotClean");
            msg.str("");
            msg<<"Processing slice "<<z<<" of "<<image.Size(2);
            m_logger.message(msg.str());
            kipl::base::TImage<float,2> slice = kipl::base::ExtractSlice(image, z, kipl::base::eImagePlanes::ImagePlaneXY);
            conditionImage(slice);
            process2D_single(slice, quantile, threshold, method, thresholdMethod, dilation);
            kipl::base::InsertSlice(slice, image, z, kipl::base::eImagePlanes::ImagePlaneXY);
        }
    }
}

void SortSpotClean::conditionImage(kipl::base::TImage<float,2>& image) const
{
    if (m_bCleanInfNan)
        replaceInfNaN(image);

    if (m_bClamp)
        kipl::segmentation::LimitDynamics(image.GetDataPtr(),image.Size(),m_clampLimits[0],m_clampLimits[1],false);
}

void SortSpotClean::process2D_single(kipl::base::TImage<float,2>& image, 
    float quantile, 
    float threshold, 
    eSortSpotQuantile method,
    eSortSpotThresholdMethod thresholdMethod,
    kipl::base::eConnectivity dilation)
{
    kipl::base::TImage<float,2> result(image.dims());

    kipl::base::ImagePatchExtractor<float,2> extractor(image.dims(), fitPatchSize(image.dims(),m_patchSize), 2 );

    auto patches = extractor.getAllSubImages();

    std::ostringstream msg;
    // msg<<"Processing 2D image with patch-wise processing. Image size: "<<image.Size(0)<<"x"<<image.Size(1)<<", Number of patches: "<<patches.size();
    // m_logger.message(msg.str());

    for (auto & p : patches)
    {
        auto patch = p.extract(image);
        findAndCleanSpots(patch, threshold, quantile, method, thresholdMethod, dilation);
        p.insert(patch,result);
    }

    image = result;
}

void SortSpotClean::process2D_parallel(kipl::base::TImage<float,2>& image, 
    float quantile, 
    float threshold, 
    eSortSpotQuantile method, 
    eSortSpotThresholdMethod thresholdMethod,
    kipl::base::eConnectivity dilation)
{
    kipl::base::TImage<float,2> result(image.dims());

    kipl::base::ImagePatchExtractor<float,2> extractor(image.dims(), fitPatchSize(image.dims(),m_patchSize), 2 );

    auto patches = extractor.getAllSubImages();

    auto pImage  = &image;
    auto pResult = &result;
    auto pp      = &patches;
    TaskExceptions exceptions;
    auto pExceptions = &exceptions;

    size_t blockSize = extractor.size() / static_cast<size_t>(m_nNumberOfThreads);
    size_t blockRest = extractor.size() % static_cast<size_t>(m_nNumberOfThreads);
    size_t first = 0UL;
    size_t last  = 0UL;
    
    for (size_t i=0; i<static_cast<size_t>(m_nNumberOfThreads); ++i) 
    {
        last = first + blockSize + (i<blockRest ? 1UL : 0UL);
        
        m_threadPool->enqueue([this, pImage, pResult, pp, pExceptions, threshold, quantile, method, thresholdMethod, dilation, first, last]() 
        {
            pExceptions->run([&]()
            {
                for (size_t j=first; j<last; ++j)
                {
                    auto patch = (*pp)[j].extract(*pImage);
                    this->findAndCleanSpots(patch, threshold, quantile, method, thresholdMethod, dilation);
                    (*pp)[j].insert(patch,*pResult);
                }
            });
        });
        first = last;
    }
    m_threadPool->barrier();
    exceptions.rethrow();
    image = result;
}

void SortSpotClean::findAndCleanSpots(kipl::base::TImage<float,2>& image, 
    float threshold, 
    float quantile, 
    eSortSpotQuantile method,
    eSortSpotThresholdMethod thresholdMethod,
    kipl::base::eConnectivity dilation)
{
    auto spotPositions = findSpots(image, quantile, threshold, method, thresholdMethod);
    std::ostringstream msg;
    msg<<"Found "<<spotPositions.size()<<" spots to clean using q="<<quantile<<" and th="<<threshold<<".";
    m_logger.debug(msg.str());

    if (dilation != kipl::base::eConnectivity::none)
    {
        spotPositions = kipl::algorithms::dilate_points(spotPositions, image.dims(), dilation);
    }

    kipl::morphology::RepairHoles(image, spotPositions, m_connectivity);
    // m_mask = createSpotMask(image, spotPositions);
}

std::vector<size_t> SortSpotClean::findSpots(kipl::base::TImage<float,2>& image, 
    float quantile, 
    float threshold, 
    eSortSpotQuantile method,
    eSortSpotThresholdMethod thresholdMethod)
{
    std::vector<size_t> spotPositions;

    auto idxSort = kipl::algorithms::arg_sort(image.GetDataPtr(), image.GetDataPtr() + image.Size());

    size_t startIdx = 0UL;
    size_t endIdx   = idxSort.size();

    switch (method)
    {
    case eSortSpotQuantile::All:
        m_logger.warning("Spot detection quantile 'All' specified, all pixels will be used.");
        return spotPositions;
        break;
    case eSortSpotQuantile::BrightSpots:
        startIdx = 0UL;
        endIdx   = static_cast<size_t>(static_cast<float>(image.Size()) * quantile);

        break;
    case eSortSpotQuantile::DarkSpots:
        // sorted in ascending order: the darkest pixels are the candidates, the fit uses the rest
        startIdx = static_cast<size_t>(static_cast<float>(image.Size()) * (1.0f - quantile));
        break;
    case eSortSpotQuantile::Both:
        startIdx = static_cast<size_t>(static_cast<float>(image.Size()) * 0.5f * (1.0f - quantile));
        endIdx   = static_cast<size_t>(static_cast<float>(image.Size()) * (0.5f + 0.5f * quantile));
    
        break;
    default:
        m_logger.error("Unknown spot detection quantile specified.");
        throw ImagingException("Unknown spot detection quantile specified in SortSpotClean.");
        break;
    }

    size_t N = endIdx - startIdx;

    std::vector<float> x(N);
    std::vector<float> y(N);

    float * pData = image.GetDataPtr();
    for (size_t i = 0UL; i < N; ++i)
    {
        size_t idx = idxSort[i+startIdx];
        float val  = pData[idx];

        x[i] = static_cast<float>(i+startIdx);
        y[i] = val;
    }

    auto fitCoeffs = kipl::math::polyFit(x, y, 1);

    kipl::math::Statistics stats;

    for (size_t i = startIdx; i < endIdx; ++i)
    {
        float fittedVal = fitCoeffs[0] + fitCoeffs[1] * static_cast<float>(i);
        stats.put(std::fabs(pData[idxSort[i]] - fittedVal));
    }    

    float th = 0.0f;
    switch (thresholdMethod)
    {
    case eSortSpotThresholdMethod::ConfidenceInterval:
        th = stats.s() * threshold;
        break;
    case eSortSpotThresholdMethod::Absolute:
        th = threshold;
        break;
    default:
        m_logger.error("Unknown spot detection method specified.");
        throw ImagingException("Unknown spot detection method specified in SortSpotClean.",__FILE__,__LINE__);
        break;
    }

    for (size_t i = 0UL; i < startIdx; ++i)
    {
        float fittedVal = fitCoeffs[0] + fitCoeffs[1] * static_cast<float>(i);
        if (std::fabs(pData[idxSort[i]] - fittedVal) > th)
        {
            spotPositions.push_back(idxSort[i]);
        }
    }

    for (size_t i = endIdx; i < image.Size(); ++i)
    {
        float fittedVal = fitCoeffs[0] + fitCoeffs[1] * static_cast<float>(i);
        if (std::fabs(pData[idxSort[i]] - fittedVal) > th)
        {
            spotPositions.push_back(idxSort[i]);
        }
    }

    return spotPositions;
}   

kipl::base::TImage<float> SortSpotClean::createSpotMask( kipl::base::TImage<float,2>& image, 
                                                         const std::vector<size_t>& spotPositions)
{
    m_mask.resize(image.dims());
    auto& mask = m_mask;
    mask = 0;
    auto pMaskData = mask.GetDataPtr();
    for (const auto& pos : spotPositions)
    {
        pMaskData[pos] = 1.0f; // Mark spots in the mask
    }

    return mask;
}

void SortSpotClean::setConnectivity(kipl::base::eConnectivity conn)
{
    if (conn != kipl::base::eConnectivity::conn4 &&
        conn != kipl::base::eConnectivity::conn8)
    {
        m_logger.error("Invalid connectivity specified.");
        throw ImagingException("Invalid connectivity specified in SortSpotClean.");
    }

    m_connectivity = conn;
}

kipl::base::eConnectivity SortSpotClean::connectivity()
{
    // Implementation here
    return m_connectivity; // Example return value
}

void SortSpotClean::setLimits(bool bClamp, float fMin, float fMax)
{
    m_bClamp = bClamp;
    m_clampLimits[0] = fMin;
    m_clampLimits[1] = fMax;
}

std::vector<float> SortSpotClean::clampLimits()
{
    // Implementation here
    return m_clampLimits; // Example return value
}

bool SortSpotClean::clampActive()
{
    // Implementation here
    return m_bClamp; // Example return value
}

void SortSpotClean::setCleanInfNan(bool activate)
{
    // Implementation here
    m_bCleanInfNan = activate;
}

bool SortSpotClean::cleanInfNan()
{
    // Implementation here
    return m_bCleanInfNan; // Example return value
}

void SortSpotClean::useThreading(bool x)
{
    m_bUseThreading = x;
    if (m_bUseThreading)
    {
        m_nNumberOfThreads = std::thread::hardware_concurrency();

        if (m_threadPool == nullptr)
        {
            m_threadPool = new kipl::utilities::ThreadPool(m_nNumberOfThreads);
        }

        m_logger.message("Multi-thread processing using thread pool (" + std::to_string(m_threadPool->pool_size()) + " threads) is enabled.");
    }
    else
    {
        m_logger.message("Single-thread processing");
        m_nNumberOfThreads = 1;
        if (m_threadPool != nullptr)
        {
            delete m_threadPool;
            m_threadPool = nullptr;
        }
    }
}

bool SortSpotClean::isThreaded()
{
    return m_bUseThreading; // Example return value
}
    
int SortSpotClean::numberOfThreads()
{
    return m_nNumberOfThreads; // Example return value
}

bool SortSpotClean::updateStatus(float val, std::string msg)
{
    if (m_interactor!=nullptr) {
        return m_interactor->SetProgress(val,msg);
    }

    return false;
}

}

std::string IMAGINGALGORITHMSSHARED_EXPORT enum2string(ImagingAlgorithms::eSortSpotQuantile esq)
{
    switch (esq)
    {
    case ImagingAlgorithms::eSortSpotQuantile::All:
        return "All";
    case ImagingAlgorithms::eSortSpotQuantile::BrightSpots:
        return "BrightSpots";
    case ImagingAlgorithms::eSortSpotQuantile::DarkSpots:
        return "DarkSpots";
    case ImagingAlgorithms::eSortSpotQuantile::Both:
        return "Both";
    default:
        return "Unknown";
    }
}
void IMAGINGALGORITHMSSHARED_EXPORT string2enum(const std::string &str,ImagingAlgorithms::eSortSpotQuantile &esq)
{
    if (str == "All")
    {
        esq = ImagingAlgorithms::eSortSpotQuantile::All;
    }
    else if (str == "BrightSpots")
    {
        esq = ImagingAlgorithms::eSortSpotQuantile::BrightSpots;
    }
    else if (str == "DarkSpots")
    {
        esq = ImagingAlgorithms::eSortSpotQuantile::DarkSpots;
    }
    else if (str == "Both")
    {
        esq = ImagingAlgorithms::eSortSpotQuantile::Both;
    }
    else
    {
        throw ImagingException("Unknown eSortSpotQuantile string: " + str,__FILE__,__LINE__);
    }
}   

std::ostream IMAGINGALGORITHMSSHARED_EXPORT & operator<<(std::ostream &os, const ImagingAlgorithms::eSortSpotQuantile &esq)
{
    os << enum2string(esq);
    return os;
}

std::string IMAGINGALGORITHMSSHARED_EXPORT enum2string(ImagingAlgorithms::eSortSpotThresholdMethod estm)
{
    switch (estm)
    {
    case ImagingAlgorithms::eSortSpotThresholdMethod::ConfidenceInterval:
        return "ConfidenceInterval";
    case ImagingAlgorithms::eSortSpotThresholdMethod::Absolute:
        return "Absolute";
    default:
        return "Unknown";
    }
}
void IMAGINGALGORITHMSSHARED_EXPORT string2enum(const std::string &str,ImagingAlgorithms::eSortSpotThresholdMethod &estm)
{
    if (str == "ConfidenceInterval")
    {
        estm = ImagingAlgorithms::eSortSpotThresholdMethod::ConfidenceInterval;
    }
    else if (str == "Absolute")
    {
        estm = ImagingAlgorithms::eSortSpotThresholdMethod::Absolute;
    }
    else
    {
        throw ImagingException("Unknown eSortSpotThresholdMethod string: " + str,__FILE__,__LINE__);
    }
}   

std::ostream IMAGINGALGORITHMSSHARED_EXPORT & operator<<(std::ostream &os, const ImagingAlgorithms::eSortSpotThresholdMethod &estm)
{
    os << enum2string(estm);
    return os;
}
