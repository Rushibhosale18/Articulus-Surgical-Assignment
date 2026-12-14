#include "CircleRasterizer.h"
#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>
#include <limits>

void CircleRasterizer::rasterize(GridModel& grid,
                                 double centerX,
                                 double centerY,
                                 double radius,
                                 RasterizationResult& outResult)
{
    outResult.reset();
    grid.clearSelection();

    outResult.centerX = centerX;
    outResult.centerY = centerY;
    outResult.originalRadius = radius;

    const double spacing = grid.getSpacing();
    if (!GeometryUtils::isFiniteValue(centerX) ||
        !GeometryUtils::isFiniteValue(centerY) ||
        !GeometryUtils::isFiniteValue(radius) ||
        radius <= 1e-6 ||
        spacing <= 0.0)
    {
        return;
    }

    // Divide circumference into adaptive angular sectors (~0.5 grid spacing per sector)
    // so both small and large circles achieve continuous circumference coverage
    // without selecting interior points.
    const double circumference = 2.0 * GeometryUtils::PI * radius;
    const double targetArcLength = 0.5 * spacing;
    int numSectors = static_cast<int>(std::ceil(circumference / targetArcLength));
    numSectors = (std::max)(16, (std::min)(360, numSectors));

    // Half-diagonal of a grid cell is ~0.7071 * spacing; 0.75 * spacing ensures every
    // cell intersected by the circle has a valid candidate without grabbing interior points.
    const double maxRadialError = 0.75 * spacing;

    std::vector<int> bestIndexPerSector(static_cast<size_t>(numSectors), -1);
    std::vector<double> bestErrorPerSector(static_cast<size_t>(numSectors),
                                           (std::numeric_limits<double>::max)());

    const std::vector<GridModel::GridPoint>& points = grid.getPoints();
    std::vector<double> pointDistances(points.size(), 0.0);

    for (size_t i = 0; i < points.size(); ++i)
    {
        const double dx = points[i].x - centerX;
        const double dy = points[i].y - centerY;
        const double dist = std::sqrt(dx * dx + dy * dy);
        pointDistances[i] = dist;

        const double radialError = std::abs(dist - radius);
        if (radialError > maxRadialError)
        {
            continue;
        }

        const double angle = GeometryUtils::normalizeAngleRadians(std::atan2(dy, dx));
        int sector = static_cast<int>((angle / (2.0 * GeometryUtils::PI)) * static_cast<double>(numSectors));
        if (sector >= numSectors)
        {
            sector = numSectors - 1;
        }

        const size_t sectorIdx = static_cast<size_t>(sector);
        if (radialError < bestErrorPerSector[sectorIdx])
        {
            bestErrorPerSector[sectorIdx] = radialError;
            bestIndexPerSector[sectorIdx] = static_cast<int>(i);
        }
    }

    // Deduplicate selected point indices across adjacent sectors.
    std::vector<bool> alreadySelected(points.size(), false);
    for (int s = 0; s < numSectors; ++s)
    {
        const int idx = bestIndexPerSector[static_cast<size_t>(s)];
        if (idx >= 0 && !alreadySelected[static_cast<size_t>(idx)])
        {
            alreadySelected[static_cast<size_t>(idx)] = true;
            outResult.selectedPointIndices.push_back(idx);
            grid.setPointSelected(idx, true);
        }
    }

    if (outResult.selectedPointIndices.empty())
    {
        return;
    }

    double minDist = (std::numeric_limits<double>::max)();
    double maxDist = 0.0;
    for (size_t i = 0; i < outResult.selectedPointIndices.size(); ++i)
    {
        const int idx = outResult.selectedPointIndices[i];
        const double d = pointDistances[static_cast<size_t>(idx)];
        if (d < minDist)
        {
            minDist = d;
        }
        if (d > maxDist)
        {
            maxDist = d;
        }
    }

    outResult.innerRadius = minDist;
    outResult.outerRadius = maxDist;
    outResult.hasSelectedPoints = true;
}
