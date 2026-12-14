#include "GridModel.h"
#include <algorithm>
#include <cmath>
#include <limits>

GridModel::GridModel()
    : _points(GRID_TOTAL_POINTS)
    , _spacing(0.0)
    , _layoutWidth(0)
    , _layoutHeight(0)
{
    for (int r = 0; r < GRID_ROWS; ++r)
    {
        for (int c = 0; c < GRID_COLUMNS; ++c)
        {
            const int idx = r * GRID_COLUMNS + c;
            _points[idx].row = r;
            _points[idx].col = c;
            _points[idx].x = 0.0;
            _points[idx].y = 0.0;
            _points[idx].selected = false;
        }
    }
}

void GridModel::updateLayout(unsigned int canvasWidth,
                             unsigned int canvasHeight,
                             unsigned int topMargin,
                             unsigned int bottomMargin)
{
    if (canvasWidth == 0 || canvasHeight == 0)
    {
        return;
    }

    _layoutWidth = canvasWidth;
    _layoutHeight = canvasHeight;

    const double width = static_cast<double>(canvasWidth);
    const double height = static_cast<double>(canvasHeight);
    const double topPad = static_cast<double>(topMargin);
    const double bottomPad = static_cast<double>(bottomMargin);
    const double availHeight = (std::max)(40.0, height - topPad - bottomPad);
    const double minDim = (std::min)(width, availHeight);

    // Reserve one grid-spacing margin around the shorter usable dimension so all
    // 20x20 points remain uniformly spaced, square, and centered after resize.
    const int maxSpanCount = (std::max)(GRID_ROWS, GRID_COLUMNS);
    _spacing = minDim / static_cast<double>(maxSpanCount + 1);
    if (_spacing < 1.0)
    {
        _spacing = 1.0;
    }

    const double gridWidth = static_cast<double>(GRID_COLUMNS - 1) * _spacing;
    const double gridHeight = static_cast<double>(GRID_ROWS - 1) * _spacing;
    const double originX = (width - gridWidth) * 0.5;
    const double originY = topPad + (availHeight - gridHeight) * 0.5;

    for (int r = 0; r < GRID_ROWS; ++r)
    {
        for (int c = 0; c < GRID_COLUMNS; ++c)
        {
            const int idx = r * GRID_COLUMNS + c;
            _points[idx].x = originX + static_cast<double>(c) * _spacing;
            _points[idx].y = originY + static_cast<double>(r) * _spacing;
        }
    }
}

void GridModel::clearSelection()
{
    for (size_t i = 0; i < _points.size(); ++i)
    {
        _points[i].selected = false;
    }
}

const std::vector<GridModel::GridPoint>& GridModel::getPoints() const
{
    return _points;
}

int GridModel::getPointCount() const
{
    return static_cast<int>(_points.size());
}

const GridModel::GridPoint& GridModel::getPoint(int index) const
{
    return _points[static_cast<size_t>(index)];
}

void GridModel::setPointSelected(int index, bool selected)
{
    if (index >= 0 && index < static_cast<int>(_points.size()))
    {
        _points[static_cast<size_t>(index)].selected = selected;
    }
}

bool GridModel::togglePointAt(double x, double y)
{
    const int idx = findNearestPoint(x, y);
    if (idx < 0)
    {
        return false;
    }
    _points[static_cast<size_t>(idx)].selected = !_points[static_cast<size_t>(idx)].selected;
    return true;
}

int GridModel::findNearestPoint(double x, double y) const
{
    if (_points.empty() || _spacing <= 0.0)
    {
        return -1;
    }

    const double threshold = getSelectionThreshold();
    const double thresholdSq = threshold * threshold;

    int nearestIndex = -1;
    double bestDistSq = (std::numeric_limits<double>::max)();

    for (size_t i = 0; i < _points.size(); ++i)
    {
        const double distSq = GeometryUtils::distanceSquared(x, y, _points[i].x, _points[i].y);
        if (distSq < bestDistSq)
        {
            bestDistSq = distSq;
            nearestIndex = static_cast<int>(i);
        }
    }

    if (nearestIndex >= 0 && bestDistSq <= thresholdSq)
    {
        return nearestIndex;
    }
    return -1;
}

std::vector<GeometryUtils::Point2D> GridModel::getSelectedCoordinates() const
{
    std::vector<GeometryUtils::Point2D> selectedPoints;
    for (size_t i = 0; i < _points.size(); ++i)
    {
        if (_points[i].selected)
        {
            selectedPoints.push_back(GeometryUtils::Point2D(_points[i].x, _points[i].y));
        }
    }
    return selectedPoints;
}

int GridModel::getSelectedCount() const
{
    int count = 0;
    for (size_t i = 0; i < _points.size(); ++i)
    {
        if (_points[i].selected)
        {
            ++count;
        }
    }
    return count;
}

double GridModel::getSpacing() const
{
    return _spacing;
}

double GridModel::getSelectionThreshold() const
{
    // 45% of spacing guarantees non-overlapping circular hit regions around each grid dot.
    return _spacing * 0.45;
}

void GridModel::getBounds(double& minX, double& minY, double& maxX, double& maxY) const
{
    if (_points.empty())
    {
        minX = minY = maxX = maxY = 0.0;
        return;
    }
    minX = _points.front().x;
    minY = _points.front().y;
    maxX = _points.back().x;
    maxY = _points.back().y;
}
