#ifndef GRID_MODEL_H
#define GRID_MODEL_H

#include "GeometryUtils.h"
#include <vector>

//! Centralized 20x20 grid model separating logical grid indices from canvas pixel coordinates.
class GridModel
{
public:
    static const int GRID_ROWS = 20;
    static const int GRID_COLUMNS = 20;
    static const int GRID_TOTAL_POINTS = GRID_ROWS * GRID_COLUMNS;

    //! Represents a single point on the 20x20 grid.
    struct GridPoint
    {
        int row;
        int col;
        double x;
        double y;
        bool selected;

        GridPoint()
            : row(0)
            , col(0)
            , x(0.0)
            , y(0.0)
            , selected(false)
        {
        }
    };

    GridModel();

    //! Recomputes centered uniform grid point positions within the canvas area,
    //! reserving optional top and bottom HUD margins while preserving selection state.
    void updateLayout(unsigned int canvasWidth,
                      unsigned int canvasHeight,
                      unsigned int topMargin = 0,
                      unsigned int bottomMargin = 0);

    //! Resets all grid points to unselected (gray).
    void clearSelection();

    //! Returns read-only access to all 400 grid points.
    const std::vector<GridPoint>& getPoints() const;

    //! Returns the number of points in the grid (always 400).
    int getPointCount() const;

    //! Returns a specific grid point by flat index [0, 399].
    const GridPoint& getPoint(int index) const;

    //! Sets the selection state of a point by flat index [0, 399].
    void setPointSelected(int index, bool selected);

    //! Toggles the selection state of the nearest point within selection threshold.
    //! Returns true if a point was within threshold and toggled; false otherwise.
    bool togglePointAt(double x, double y);

    //! Finds the index of the nearest grid point within the click threshold, or -1 if none.
    int findNearestPoint(double x, double y) const;

    //! Collects the canvas coordinates of all currently selected points.
    std::vector<GeometryUtils::Point2D> getSelectedCoordinates() const;

    //! Returns the number of currently selected points.
    int getSelectedCount() const;

    //! Returns the uniform horizontal and vertical spacing between adjacent grid points in pixels.
    double getSpacing() const;

    //! Returns the maximum distance from a point center considered a valid click hit.
    double getSelectionThreshold() const;

    //! Outputs the bounding coordinates of the 20x20 grid points (minX, minY, maxX, maxY).
    void getBounds(double& minX, double& minY, double& maxX, double& maxY) const;

private:
    std::vector<GridPoint> _points;
    double _spacing;
    unsigned int _layoutWidth;
    unsigned int _layoutHeight;
};

#endif // GRID_MODEL_H
