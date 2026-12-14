#ifndef ELLIPSE_FITTER_H
#define ELLIPSE_FITTER_H

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Direct least-squares constrained ellipse fitter (4ac - b^2 > 0)
//! using centered/normalized coordinates and a reduced 3x3 eigensystem.
class EllipseFitter
{
public:
    struct FitResult
    {
        bool success;
        double centerX;
        double centerY;
        double semiMajor;
        double semiMinor;
        double angleRadians;
        double rmsAlgebraicError;
        std::string errorMessage;

        FitResult()
            : success(false)
            , centerX(0.0)
            , centerY(0.0)
            , semiMajor(0.0)
            , semiMinor(0.0)
            , angleRadians(0.0)
            , rmsAlgebraicError(0.0)
        {
        }

        void reset()
        {
            success = false;
            centerX = 0.0;
            centerY = 0.0;
            semiMajor = 0.0;
            semiMinor = 0.0;
            angleRadians = 0.0;
            rmsAlgebraicError = 0.0;
            errorMessage.clear();
        }
    };

    //! Fits an ellipse Ax^2 + Bxy + Cy^2 + Dx + Ey + F = 0 to the provided points.
    //! Rejects fewer than 5 distinct points, collinear inputs, and degenerate conics.
    static FitResult fit(const std::vector<GeometryUtils::Point2D>& points);

private:
    static double cubeRoot(double value);
    static bool invert3x3(const double input[3][3], double inverse[3][3]);
    static void multiply3x3(const double A[3][3], const double B[3][3], double out[3][3]);
    static void multiply3x3Vec(const double A[3][3], const double v[3], double out[3]);
    static std::vector<double> solveCubicRealRoots(const double M[3][3]);
    static void computeNullVector3x3(const double A[3][3], double out[3]);
};

#endif // ELLIPSE_FITTER_H
