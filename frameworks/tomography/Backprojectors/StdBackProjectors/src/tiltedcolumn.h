//<LICENSE>

#ifndef TILTEDCOLUMN_H
#define TILTEDCOLUMN_H

#include <cstddef>
#include <vector>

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

/// Back-projects one projection on one pillar of slices with a tilted acquisition axis.
///
/// Each slice has its own position on the detector, position-shift[slice]. Mostly many slices in a row are between the same
/// two pixel columns; only where the position passes a pixel, the pixels are collected slice by slice.
/// \param interpolate linear interpolation between two pixel columns, otherwise the column of the truncated position
/// \param projection first pixel column of the projection, slices along the columns
/// \param columnLength distance between two pixel columns
/// \param lastColumn slices with a pixel column after this one are skipped, as are those before the first column
/// \param position position on the detector without tilt
/// \param shiftVector shift of the position in each slice (StdBackProjectorBase::TiltShift), monotonic
/// \param column the pillar, length shiftVector.size()/4
template <bool interpolate>
inline void BackProjectTiltedColumn(const float *projection, size_t columnLength, int lastColumn, float position,
                                    const std::vector<float> &shiftVector, __m128 *column)
{
    const float * const shift = shiftVector.data();
    const size_t groups       = shiftVector.size()/4;
    const size_t runLength    = 8; // Groups of four slices that are tested together for the same pixel column

    const __m128 position4 = _mm_set_ps1(position);
    const __m128 one       = _mm_set_ps1(1.0f);
    const __m128 noSign    = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));

    const auto pixelColumn = [=](size_t slice) { return static_cast<int>(position-shift[slice]); };
    const auto add = [=](size_t g, __m128 left, __m128 right, __m128 pixel)
    {
        if constexpr (interpolate)
        {
            const __m128 weightRight = _mm_and_ps(noSign,_mm_sub_ps(_mm_sub_ps(position4,_mm_loadu_ps(shift+4*g)),pixel));
            const __m128 weightLeft  = _mm_sub_ps(one,weightRight);
            left = _mm_add_ps(_mm_mul_ps(left,weightLeft),_mm_mul_ps(right,weightRight));
        }
        column[g] = _mm_add_ps(column[g],left);
    };
    // Groups first to last-1, all slices between the pixel columns n and n+1
    const auto addRun = [=](size_t first, size_t last, int n)
    {
        if ((n<0) || (lastColumn<n))
            return;
        const float *pixels = projection+static_cast<size_t>(n)*columnLength;
        const __m128 pixel  = _mm_set_ps1(static_cast<float>(n));
        for (size_t g=first; g<last; ++g)
            add(g,_mm_loadu_ps(pixels+4*g),_mm_loadu_ps(pixels+columnLength+4*g),pixel);
    };

    size_t g = 0;
    while (g<groups)
    {
        const size_t first = g;
        const int n = pixelColumn(4*first);
        while ((g+runLength<=groups) && (pixelColumn(4*(g+runLength)-1)==n))
            g += runLength;
        while ((g<groups) && (pixelColumn(4*g+3)==n))
            ++g;
        addRun(first,g,n);

        // The position passes a pixel within this group
        if ((g<groups) && (pixelColumn(4*g)==n))
        {
            float left[4], right[4], pixel[4];
            for (size_t i=0; i<4; ++i)
            {
                const int k         = pixelColumn(4*g+i);
                const bool inside   = (0<=k) && (k<=lastColumn);
                const float *pixels = projection+static_cast<size_t>(inside ? k : 0)*columnLength+4*g+i;
                left[i]  = inside ? pixels[0]            : 0.0f;
                right[i] = inside ? pixels[columnLength] : 0.0f;
                pixel[i] = static_cast<float>(k);
            }
            add(g,_mm_loadu_ps(left),_mm_loadu_ps(right),_mm_loadu_ps(pixel));
            ++g;
        }
    }
}

#endif
