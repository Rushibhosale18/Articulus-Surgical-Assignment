#include "CircleFitter.h"
#include <algorithm>
#include <cmath>

bool CircleFitter::solveLinearSystem3x3(double A[3][3], double b[3], double x[3])
{
    double matrixScale = 0.0;
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            if (!GeometryUtils::isFiniteValue(A[r][c]))
            {
                return false;
            }
            matrixScale = (std::max)(matrixScale, std::abs(A[r][c]));
        }
        if (!GeometryUtils::isFiniteValue(b[r]))
        {
            return false;
        }
    }

    const double pivotTolerance = 1e-9 * (std::max)(1.0, matrixScale);

    // Forward elimination with partial pivoting.
    for (int col = 0; col < 3; ++col)
    {
        int pivotRow = col;
        double maxAbs = std::abs(A[col][col]);
        for (int row = col + 1; row < 3; ++row)
        {
            const double val = std::abs(A[row][col]);
            if (val > maxAbs)
            {
                maxAbs = val;
                pivotRow = row;
            }
        }

        if (maxAbs <= pivotTolerance)
        {
            return false;
        }

        if (pivotRow != col)
        {
            for (int c = col; c < 3; ++c)
            {
                std::swap(A[col][c], A[pivotRow][c]);
            }
            std::swap(b[col], b[pivotRow]);
        }

        const double pivot = A[col][col];
        for (int row = col + 1; row < 3; ++row)
        {
            const double factor = A[row][col] / pivot;
            A[row][col] = 0.0;
            for (int c = col + 1; c < 3; ++c)
            {
                A[row][c] -= factor * A[col][c];
            }
            b[row] -= factor * b[col];
        }
    }

    // Back substitution.
    for (int row = 2; row >= 0; --row)
    {
        if (std::abs(A[row][row]) <= pivotTolerance)
        {
            return false;
        }
        double sum = b[row];
        for (int c = row + 1; c < 3; ++c)
        {
            sum -= A[row][c] * x[c];
        }
        x[row] = sum / A[row][row];
        if (!GeometryUtils::isFiniteValue(x[row]))
        {
            return false;
        }
    }

    return true;
}

CircleFitter::FitResult CircleFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    FitResult result;

    // Deduplicate points so repeated coordinates cannot disguise degenerate inputs.
    std::vector<GeometryUtils::Point2D> uniquePoints;
    uniquePoints.reserve(points.size());
    for (size_t i = 0; i < points.size(); ++i)
    {
        if (!GeometryUtils::isFiniteValue(points[i].x) ||
            !GeometryUtils::isFiniteValue(points[i].y))
        {
            result.errorMessage = "Input contains non-finite coordinates.";
            return result;
        }

        bool isDuplicate = false;
        for (size_t j = 0; j < uniquePoints.size(); ++j)
        {
            if (GeometryUtils::distanceSquared(points[i].x, points[i].y,
                                               uniquePoints[j].x, uniquePoints[j].y) <= 1e-18)
            {
                isDuplicate = true;
                break;
            }
        }
        if (!isDuplicate)
        {
            uniquePoints.push_back(points[i]);
        }
    }

    const size_t n = uniquePoints.size();
    if (n < 3)
    {
        result.errorMessage = "At least 3 distinct non-collinear points are required to fit a circle.";
        return result;
    }

    // Compute centroid and translate coordinates for numerical stability.
    double meanX = 0.0;
    double meanY = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        meanX += uniquePoints[i].x;
        meanY += uniquePoints[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    double sumSqCentered = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double u = uniquePoints[i].x - meanX;
        const double v = uniquePoints[i].y - meanY;
        sumSqCentered += u * u + v * v;
    }

    const double scale = std::sqrt(sumSqCentered / static_cast<double>(n));
    if (!GeometryUtils::isFiniteValue(scale) || scale <= GeometryUtils::EPSILON)
    {
        result.errorMessage = "Selected points are coincident or numerically degenerate.";
        return result;
    }

    // Build 3x3 normal equations in centered, RMS-scaled coordinates:
    // u^2 + v^2 + A*u + B*v + C = 0
    double sumUU = 0.0;
    double sumVV = 0.0;
    double sumUV = 0.0;
    double sumU = 0.0;
    double sumV = 0.0;
    double rhs0 = 0.0;
    double rhs1 = 0.0;
    double rhs2 = 0.0;

    for (size_t i = 0; i < n; ++i)
    {
        const double u = (uniquePoints[i].x - meanX) / scale;
        const double v = (uniquePoints[i].y - meanY) / scale;
        const double r2 = u * u + v * v;

        sumUU += u * u;
        sumVV += v * v;
        sumUV += u * v;
        sumU += u;
        sumV += v;

        rhs0 -= u * r2;
        rhs1 -= v * r2;
        rhs2 -= r2;
    }

    double normalMatrix[3][3] = {
        { sumUU, sumUV, sumU },
        { sumUV, sumVV, sumV },
        { sumU,  sumV,  static_cast<double>(n) }
    };
    double rhs[3] = { rhs0, rhs1, rhs2 };
    double solution[3] = { 0.0, 0.0, 0.0 };

    if (!solveLinearSystem3x3(normalMatrix, rhs, solution))
    {
        result.errorMessage = "Selected points are collinear or ill-conditioned; cannot fit a unique circle.";
        return result;
    }

    const double A = solution[0];
    const double B = solution[1];
    const double C = solution[2];

    const double normCenterX = -0.5 * A;
    const double normCenterY = -0.5 * B;
    const double normRadiusSq = 0.25 * (A * A + B * B) - C;

    if (!GeometryUtils::isFiniteValue(normCenterX) ||
        !GeometryUtils::isFiniteValue(normCenterY) ||
        !GeometryUtils::isFiniteValue(normRadiusSq) ||
        normRadiusSq <= 1e-12)
    {
        result.errorMessage = "Computed circle has invalid or non-positive radius.";
        return result;
    }

    const double normRadius = std::sqrt(normRadiusSq);
    if (!GeometryUtils::isFiniteValue(normRadius) || normRadius > 1e5)
    {
        result.errorMessage = "Selected points are nearly collinear (circle radius diverges).";
        return result;
    }

    // Transform fitted parameters back into original canvas pixel coordinates.
    result.centerX = meanX + scale * normCenterX;
    result.centerY = meanY + scale * normCenterY;
    result.radius = scale * normRadius;

    if (!GeometryUtils::isFiniteValue(result.centerX) ||
        !GeometryUtils::isFiniteValue(result.centerY) ||
        !GeometryUtils::isFiniteValue(result.radius) ||
        result.radius <= 0.0)
    {
        result.errorMessage = "Recovered circle parameters are not finite.";
        result.success = false;
        return result;
    }

    double sumSqResidual = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double d = GeometryUtils::distance(uniquePoints[i].x, uniquePoints[i].y,
                                                 result.centerX, result.centerY);
        const double err = d - result.radius;
        sumSqResidual += err * err;
    }
    result.rmsResidual = std::sqrt(sumSqResidual / static_cast<double>(n));
    result.success = true;
    return result;
}
