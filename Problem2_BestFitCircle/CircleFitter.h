#ifndef CIRCLE_FITTER_H
#define CIRCLE_FITTER_H

#include "GeometryUtils.h"
#include <string>
#include <vector>

//! Algebraic least-squares circle fitter using centered/normalized coordinates
//! and Gaussian elimination with partial pivoting on the 3x3 normal equations.
class CircleFitter
{
public:
    struct FitResult
    {
        bool success;
        double centerX;
        double centerY;
        double radius;
        double rmsResidual;
        std::string errorMessage;

        FitResult()
            : success(false)
            , centerX(0.0)
            , centerY(0.0)
            , radius(0.0)
            , rmsResidual(0.0)
        {
        }

        void reset()
        {
            success = false;
            centerX = 0.0;
            centerY = 0.0;
            radius = 0.0;
            rmsResidual = 0.0;
            errorMessage.clear();
        }
    };

    //! Fits a circle (x - a)^2 + (y - b)^2 = r^2 to the provided 2D points.
    //! Rejects fewer than 3 distinct points, repeated/degenerate points, and collinear inputs.
    static FitResult fit(const std::vector<GeometryUtils::Point2D>& points);

private:
    //! Solves a 3x3 linear system A * x = b using Gaussian elimination with partial pivoting.
    static bool solveLinearSystem3x3(double A[3][3], double b[3], double x[3]);
};

#endif // CIRCLE_FITTER_H
