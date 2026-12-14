#ifndef CIRCLE_RASTERIZER_H
#define CIRCLE_RASTERIZER_H

#include "GridModel.h"
#include <vector>

//! Performs angular-sector-based circle rasterization on a GridModel and computes
//! inner and outer bounding circle radii from the selected grid points.
class CircleRasterizer
{
public:
    struct RasterizationResult
    {
        double centerX;
        double centerY;
        double originalRadius;
        double innerRadius;
        double outerRadius;
        std::vector<int> selectedPointIndices;
        bool hasSelectedPoints;

        RasterizationResult()
            : centerX(0.0)
            , centerY(0.0)
            , originalRadius(0.0)
            , innerRadius(0.0)
            , outerRadius(0.0)
            , hasSelectedPoints(false)
        {
        }

        void reset()
        {
            centerX = 0.0;
            centerY = 0.0;
            originalRadius = 0.0;
            innerRadius = 0.0;
            outerRadius = 0.0;
            selectedPointIndices.clear();
            hasSelectedPoints = false;
        }
    };

    //! Selects representative grid points along the circle circumference and computes
    //! inner (minimum distance) and outer (maximum distance) radii using the original center.
    static void rasterize(GridModel& grid,
                          double centerX,
                          double centerY,
                          double radius,
                          RasterizationResult& outResult);
};

#endif // CIRCLE_RASTERIZER_H
