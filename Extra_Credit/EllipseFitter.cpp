#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>
#include <limits>

double EllipseFitter::cubeRoot(double value)
{
    if (value < 0.0)
    {
        return -std::pow(-value, 1.0 / 3.0);
    }
    return std::pow(value, 1.0 / 3.0);
}

bool EllipseFitter::invert3x3(const double input[3][3], double inverse[3][3])
{
    double A[3][3];
    double matrixScale = 0.0;
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            A[r][c] = input[r][c];
            inverse[r][c] = (r == c) ? 1.0 : 0.0;
            matrixScale = (std::max)(matrixScale, std::abs(A[r][c]));
        }
    }

    const double pivotTol = 1e-10 * (std::max)(1.0, matrixScale);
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

        if (maxAbs <= pivotTol)
        {
            return false;
        }

        if (pivotRow != col)
        {
            for (int j = 0; j < 3; ++j)
            {
                std::swap(A[col][j], A[pivotRow][j]);
                std::swap(inverse[col][j], inverse[pivotRow][j]);
            }
        }

        const double diag = A[col][col];
        for (int j = 0; j < 3; ++j)
        {
            A[col][j] /= diag;
            inverse[col][j] /= diag;
        }

        for (int row = 0; row < 3; ++row)
        {
            if (row == col)
            {
                continue;
            }
            const double factor = A[row][col];
            for (int j = 0; j < 3; ++j)
            {
                A[row][j] -= factor * A[col][j];
                inverse[row][j] -= factor * inverse[col][j];
            }
        }
    }

    return true;
}

void EllipseFitter::multiply3x3(const double A[3][3], const double B[3][3], double out[3][3])
{
    for (int i = 0; i < 3; ++i)
    {
        for (int j = 0; j < 3; ++j)
        {
            double sum = 0.0;
            for (int k = 0; k < 3; ++k)
            {
                sum += A[i][k] * B[k][j];
            }
            out[i][j] = sum;
        }
    }
}

void EllipseFitter::multiply3x3Vec(const double A[3][3], const double v[3], double out[3])
{
    for (int i = 0; i < 3; ++i)
    {
        out[i] = A[i][0] * v[0] + A[i][1] * v[1] + A[i][2] * v[2];
    }
}

std::vector<double> EllipseFitter::solveCubicRealRoots(const double M[3][3])
{
    // Characteristic polynomial: lambda^3 - tr(M)*lambda^2 + q*lambda - det(M) = 0
    const double tr = M[0][0] + M[1][1] + M[2][2];
    double M2[3][3];
    multiply3x3(M, M, M2);
    const double tr2 = M2[0][0] + M2[1][1] + M2[2][2];
    const double qCoef = 0.5 * (tr * tr - tr2);
    const double det =
        M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
        M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);

    const double a1 = -tr;
    const double a2 = qCoef;
    const double a3 = -det;

    const double p = a2 - (a1 * a1) / 3.0;
    const double q = (2.0 * a1 * a1 * a1) / 27.0 - (a1 * a2) / 3.0 + a3;
    const double discriminant = (q * q) / 4.0 + (p * p * p) / 27.0;
    const double shift = -a1 / 3.0;

    std::vector<double> roots;
    if (discriminant <= 1e-12)
    {
        if (std::abs(p) < 1e-14)
        {
            roots.push_back(shift);
        }
        else
        {
            const double r = std::sqrt((std::max)(0.0, -(p * p * p) / 27.0));
            double cosVal = (r > 1e-15) ? (-q / (2.0 * r)) : 1.0;
            cosVal = (std::max)(-1.0, (std::min)(1.0, cosVal));
            const double phi = std::acos(cosVal);
            const double m = 2.0 * cubeRoot(r);
            for (int k = 0; k < 3; ++k)
            {
                roots.push_back(m * std::cos((phi + 2.0 * GeometryUtils::PI * static_cast<double>(k)) / 3.0) + shift);
            }
        }
    }
    else
    {
        const double sd = std::sqrt(discriminant);
        roots.push_back(cubeRoot(-0.5 * q + sd) + cubeRoot(-0.5 * q - sd) + shift);
    }

    return roots;
}

void EllipseFitter::computeNullVector3x3(const double A[3][3], double out[3])
{
    static const int rowPairs[3][2] = { { 0, 1 }, { 0, 2 }, { 1, 2 } };
    double bestResidual = (std::numeric_limits<double>::max)();
    bool found = false;

    for (int p = 0; p < 3; ++p)
    {
        const int i = rowPairs[p][0];
        const int j = rowPairs[p][1];
        const double cx = A[i][1] * A[j][2] - A[i][2] * A[j][1];
        const double cy = A[i][2] * A[j][0] - A[i][0] * A[j][2];
        const double cz = A[i][0] * A[j][1] - A[i][1] * A[j][0];
        const double norm = std::sqrt(cx * cx + cy * cy + cz * cz);
        if (norm > 1e-12)
        {
            double candidate[3] = { cx / norm, cy / norm, cz / norm };
            double av[3];
            multiply3x3Vec(A, candidate, av);
            const double res = std::sqrt(av[0] * av[0] + av[1] * av[1] + av[2] * av[2]);
            if (!found || res < bestResidual)
            {
                bestResidual = res;
                out[0] = candidate[0];
                out[1] = candidate[1];
                out[2] = candidate[2];
                found = true;
            }
        }
    }

    if (found)
    {
        return;
    }

    // Fallback when rank <= 1: pick unit vector orthogonal to largest-norm row.
    int bestRow = 0;
    double bestNormSq = -1.0;
    for (int r = 0; r < 3; ++r)
    {
        const double n2 = A[r][0] * A[r][0] + A[r][1] * A[r][1] + A[r][2] * A[r][2];
        if (n2 > bestNormSq)
        {
            bestNormSq = n2;
            bestRow = r;
        }
    }

    if (bestNormSq < 1e-14)
    {
        out[0] = 1.0;
        out[1] = 0.0;
        out[2] = 0.0;
        return;
    }

    double trial[3] = { 1.0, 0.0, 0.0 };
    if (std::abs(A[bestRow][0]) >= 0.9)
    {
        trial[0] = 0.0;
        trial[1] = 1.0;
    }

    const double cx = A[bestRow][1] * trial[2] - A[bestRow][2] * trial[1];
    const double cy = A[bestRow][2] * trial[0] - A[bestRow][0] * trial[2];
    const double cz = A[bestRow][0] * trial[1] - A[bestRow][1] * trial[0];
    const double norm = std::sqrt(cx * cx + cy * cy + cz * cz);
    out[0] = cx / norm;
    out[1] = cy / norm;
    out[2] = cz / norm;
}

EllipseFitter::FitResult EllipseFitter::fit(const std::vector<GeometryUtils::Point2D>& points)
{
    FitResult result;

    // Deduplicate input coordinates.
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
    if (n < 5)
    {
        result.errorMessage = "At least 5 distinct non-collinear points are required to fit an ellipse.";
        return result;
    }

    // Center and RMS-scale coordinates for conditioning.
    double meanX = 0.0;
    double meanY = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        meanX += uniquePoints[i].x;
        meanY += uniquePoints[i].y;
    }
    meanX /= static_cast<double>(n);
    meanY /= static_cast<double>(n);

    double sumSq = 0.0;
    for (size_t i = 0; i < n; ++i)
    {
        const double u = uniquePoints[i].x - meanX;
        const double v = uniquePoints[i].y - meanY;
        sumSq += u * u + v * v;
    }

    const double scale = std::sqrt(sumSq / static_cast<double>(n));
    if (!GeometryUtils::isFiniteValue(scale) || scale <= GeometryUtils::EPSILON)
    {
        result.errorMessage = "Selected points are coincident or numerically degenerate.";
        return result;
    }

    std::vector<GeometryUtils::Point2D> normPts(n);
    for (size_t i = 0; i < n; ++i)
    {
        normPts[i].x = (uniquePoints[i].x - meanX) / scale;
        normPts[i].y = (uniquePoints[i].y - meanY) / scale;
    }

    double S1[3][3] = { { 0.0 } };
    double S2[3][3] = { { 0.0 } };
    double S3[3][3] = { { 0.0 } };

    for (size_t i = 0; i < n; ++i)
    {
        const double u = normPts[i].x;
        const double v = normPts[i].y;
        const double d1[3] = { u * u, u * v, v * v };
        const double d2[3] = { u, v, 1.0 };

        for (int r = 0; r < 3; ++r)
        {
            for (int c = 0; c < 3; ++c)
            {
                S1[r][c] += d1[r] * d1[c];
                S2[r][c] += d1[r] * d2[c];
                S3[r][c] += d2[r] * d2[c];
            }
        }
    }

    double S3Inv[3][3];
    if (!invert3x3(S3, S3Inv))
    {
        result.errorMessage = "Selected points are collinear; cannot fit an ellipse.";
        return result;
    }

    double S2T[3][3];
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            S2T[r][c] = S2[c][r];
        }
    }

    double T[3][3];
    multiply3x3(S3Inv, S2T, T);
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            T[r][c] = -T[r][c];
        }
    }

    double S2ProdT[3][3];
    multiply3x3(S2, T, S2ProdT);

    double M0[3][3];
    for (int r = 0; r < 3; ++r)
    {
        for (int c = 0; c < 3; ++c)
        {
            M0[r][c] = S1[r][c] + S2ProdT[r][c];
        }
    }

    static const double C1Inv[3][3] = {
        { 0.0,  0.0, 0.5 },
        { 0.0, -1.0, 0.0 },
        { 0.5,  0.0, 0.0 }
    };
    double M[3][3];
    multiply3x3(C1Inv, M0, M);

    const std::vector<double> roots = solveCubicRealRoots(M);
    double bestA1[3] = { 0.0, 0.0, 0.0 };
    bool foundEllipseEigenvector = false;
    double bestCost = (std::numeric_limits<double>::max)();

    for (size_t k = 0; k < roots.size(); ++k)
    {
        double shifted[3][3];
        for (int r = 0; r < 3; ++r)
        {
            for (int c = 0; c < 3; ++c)
            {
                shifted[r][c] = M[r][c] - ((r == c) ? roots[k] : 0.0);
            }
        }

        double candidate[3];
        computeNullVector3x3(shifted, candidate);
        const double ellipseConstraint = 4.0 * candidate[0] * candidate[2] - candidate[1] * candidate[1];
        if (ellipseConstraint > 1e-10)
        {
            double M0v[3];
            multiply3x3Vec(M0, candidate, M0v);
            const double cost = candidate[0] * M0v[0] + candidate[1] * M0v[1] + candidate[2] * M0v[2];
            if (!foundEllipseEigenvector || cost < bestCost)
            {
                bestCost = cost;
                bestA1[0] = candidate[0];
                bestA1[1] = candidate[1];
                bestA1[2] = candidate[2];
                foundEllipseEigenvector = true;
            }
        }
    }

    if (!foundEllipseEigenvector)
    {
        result.errorMessage = "Point distribution does not form a valid non-degenerate ellipse.";
        return result;
    }

    double a2[3];
    multiply3x3Vec(T, bestA1, a2);

    const double a = bestA1[0];
    const double b = bestA1[1];
    const double c = bestA1[2];
    const double d = a2[0];
    const double e = a2[1];
    const double f = a2[2];

    const double disc = b * b - 4.0 * a * c;
    if (!GeometryUtils::isFiniteValue(disc) || disc >= -1e-10)
    {
        result.errorMessage = "Fitted conic is not an ellipse.";
        return result;
    }

    const double u0 = (2.0 * c * d - b * e) / disc;
    const double v0 = (2.0 * a * e - b * d) / disc;
    const double num = 2.0 * (a * e * e + c * d * d - b * d * e + disc * f);
    const double rootTerm = std::sqrt((a - c) * (a - c) + b * b);

    const double denom1 = disc * (rootTerm - (a + c));
    const double denom2 = disc * (-rootTerm - (a + c));
    if (std::abs(denom1) <= 1e-14 || std::abs(denom2) <= 1e-14)
    {
        result.errorMessage = "Fitted ellipse axes are singular.";
        return result;
    }

    const double semi1Sq = num / denom1;
    const double semi2Sq = num / denom2;
    if (!GeometryUtils::isFiniteValue(semi1Sq) ||
        !GeometryUtils::isFiniteValue(semi2Sq) ||
        semi1Sq <= 1e-12 ||
        semi2Sq <= 1e-12)
    {
        result.errorMessage = "Fitted ellipse has non-positive semi-axis length.";
        return result;
    }

    double semiMajorNorm = std::sqrt(semi1Sq);
    double semiMinorNorm = std::sqrt(semi2Sq);
    if (semiMinorNorm > semiMajorNorm)
    {
        std::swap(semiMajorNorm, semiMinorNorm);
    }

    if (semiMajorNorm > 1e5)
    {
        result.errorMessage = "Points are nearly degenerate (ellipse semi-axis diverges).";
        return result;
    }

    // Disambiguate principal axis orientation by evaluating geometric residual on normalized points.
    const double theta0 = 0.5 * std::atan2(b, a - c);
    const double theta1 = theta0 + 0.5 * GeometryUtils::PI;

    double err0 = 0.0;
    double err1 = 0.0;
    const double cos0 = std::cos(theta0);
    const double sin0 = std::sin(theta0);
    const double cos1 = std::cos(theta1);
    const double sin1 = std::sin(theta1);

    for (size_t i = 0; i < n; ++i)
    {
        const double dx = normPts[i].x - u0;
        const double dy = normPts[i].y - v0;

        const double lx0 = dx * cos0 + dy * sin0;
        const double ly0 = -dx * sin0 + dy * cos0;
        const double r0 = (lx0 * lx0) / (semiMajorNorm * semiMajorNorm) +
                          (ly0 * ly0) / (semiMinorNorm * semiMinorNorm) - 1.0;
        err0 += r0 * r0;

        const double lx1 = dx * cos1 + dy * sin1;
        const double ly1 = -dx * sin1 + dy * cos1;
        const double r1 = (lx1 * lx1) / (semiMajorNorm * semiMajorNorm) +
                          (ly1 * ly1) / (semiMinorNorm * semiMinorNorm) - 1.0;
        err1 += r1 * r1;
    }

    result.centerX = meanX + scale * u0;
    result.centerY = meanY + scale * v0;
    result.semiMajor = scale * semiMajorNorm;
    result.semiMinor = scale * semiMinorNorm;
    result.angleRadians = (err0 <= err1) ? theta0 : theta1;
    result.rmsAlgebraicError = std::sqrt((std::min)(err0, err1) / static_cast<double>(n));

    if (!GeometryUtils::isFiniteValue(result.centerX) ||
        !GeometryUtils::isFiniteValue(result.centerY) ||
        !GeometryUtils::isFiniteValue(result.semiMajor) ||
        !GeometryUtils::isFiniteValue(result.semiMinor) ||
        !GeometryUtils::isFiniteValue(result.angleRadians))
    {
        result.errorMessage = "Recovered ellipse parameters are not finite.";
        result.success = false;
        return result;
    }

    result.success = true;
    return result;
}
