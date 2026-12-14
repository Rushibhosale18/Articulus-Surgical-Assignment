#ifndef GEOMETRY_UTILS_H
#define GEOMETRY_UTILS_H

namespace GeometryUtils
{
    static const double PI = 3.14159265358979323846;
    static const double EPSILON = 1e-9;

    //! Represents a 2D point in floating-point canvas coordinates.
    struct Point2D
    {
        double x;
        double y;

        Point2D() : x(0.0), y(0.0) {}
        Point2D(double px, double py) : x(px), y(py) {}
    };

    //! Returns squared Euclidean distance between (x1, y1) and (x2, y2).
    double distanceSquared(double x1, double y1, double x2, double y2);

    //! Returns Euclidean distance between (x1, y1) and (x2, y2).
    double distance(double x1, double y1, double x2, double y2);

    //! Normalizes an angle in radians to the half-open interval [0, 2*PI).
    double normalizeAngleRadians(double angleRadians);

    //! Returns true if the value is finite (neither NaN nor infinite).
    bool isFiniteValue(double value);
}

#endif // GEOMETRY_UTILS_H
