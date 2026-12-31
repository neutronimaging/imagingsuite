//<LICENSE>

#ifndef STDBACKPROJECTORBASE_H
#define STDBACKPROJECTORBASE_H
#include "StdBackProjectors_global.h"

#include <string>
#include <list>
#include <vector>
#include <base/timage.h>
#include <ReconConfig.h>
#include <BackProjectorModuleBase.h>
#include <interactors/interactionbase.h>
#include <logging/logger.h>
#include <projectionfilter.h>

class STDBACKPROJECTORS_EXPORT StdBackProjectorBase : public BackProjectorModuleBase
{
protected:
	struct ProjectionInfo {
		ProjectionInfo(const float _angle, const float _weight) : 
			angle(_angle), weight(_weight) {}
		ProjectionInfo(const ProjectionInfo & p) : angle(p.angle), weight(p.weight) {}
		const ProjectionInfo & operator=(const ProjectionInfo & p) {angle=p.angle; weight=p.weight; return *this;}
		float angle;
		float weight;
	};
public:
    StdBackProjectorBase(std::string name, BackProjectorModuleBase::eMatrixAlignment align, kipl::interactors::InteractionBase *interactor=nullptr);
	virtual ~StdBackProjectorBase(void);
	virtual size_t Process(kipl::base::TImage<float,2> proj, float angle, float weight, bool bLastProjection);
	virtual size_t Process(kipl::base::TImage<float,3> proj, std::map<std::string, std::string> parameters);
	virtual int Configure(ReconConfig config, std::map<std::string, std::string> parameters);
	virtual int Initialize() { return 0;}
	virtual std::map<std::string, std::string> GetParameters();

    virtual void SetROI(const std::vector<size_t> &roi);

	
	void GetHistogram(float *axis, size_t *hist,size_t nBins);
	void GetHistogram(std::vector<float> &axis, std::vector<size_t> &hist, size_t nBins);
    std::vector<size_t> GetMatrixDims();

	void ChangeMaskValue(float x);
	float Min();
	float Max();
	const std::vector<std::pair<size_t,size_t> > & GetMask() {return mask;}
protected:
    virtual void ClearAll();

	virtual void BackProject()=0;

    /// Shift of the position on the detector for each slice of the current block, for a tilted acquisition axis.
    /// The axis is at fCenter-shift; the shift is 0 in the slice fTiltPivotPosition, slices counted from the first row
    /// of the projections. The sign of the angle is that of ImagingAlgorithms::TomoCenter.
    std::vector<float> TiltShift(size_t slices) const;
	std::vector<std::pair<ProjectionInfo, kipl::base::TImage<float, 2> > > ProjectionList;
	kipl::base::TImage<float,3> projections;
	size_t nProjCounter; //!< Counts the projections in the buffer
	size_t SizeU;
	size_t SizeV;
	size_t SizeProj;
	size_t MatrixCenterX;

	float ProjCenter;
    // One element per projection in the buffer, allocated with the buffer in SetROI
    std::vector<float> fWeights;
    std::vector<float> fSin;
    std::vector<float> fCos;
    std::vector<float> fStartU;
    std::vector<float> fLocalStartU;

    /// Number of projections that are back-projected together. The buffer makes better use of the cache; it does not have to
    /// hold the whole scan, and more than 256 projections are not useful.
    size_t nProjectionBufferSize;
	size_t nSliceBlock;
	size_t nSubVolume[2];
	float fRotation;

    ImagingAlgorithms::ProjectionFilter filter;

};

#endif
