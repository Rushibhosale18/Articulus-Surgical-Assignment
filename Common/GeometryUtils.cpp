#include "GeometryUtils.h"
#include <cmath>

namespace GeometryUtils
{
    double distanceSquared(double x1, double y1, double x2, double y2)
    {
        const double dx = x2 - x1;
        const double dy = y2 - y1;
        return dx * dx + dy * dy;
    }

    double distance(double x1, double y1, double x2, double y2)
    {
        return std::sqrt(distanceSquared(x1, y1, x2, y2));
    }

    double normalizeAngleRadians(double angleRadians)
    {
        const double twoPi = 2.0 * PI;
        double wrapped = std::fmod(angleRadians, twoPi);
        if (wrapped < 0.0)
        {
            wrapped += twoPi;
        }
        if (wrapped >= twoPi)
        {
            wrapped -= twoPi;
        }
        return wrapped;
    }

    bool isFiniteValue(double value)
    {
        return std::isfinite(value) != 0;
    }
}
