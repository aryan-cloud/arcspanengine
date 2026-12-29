#include "Arcspan/Math/Viewport.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Arcspan::Math
{
    namespace
    {
        bool Finite(const Vec3& value) noexcept
        {
            return std::isfinite(value.x()) && std::isfinite(value.y()) && std::isfinite(value.z());
        }

        bool Homogeneous(double x, double y, double z, const Mat4& matrix,
            double& outX, double& outY, double& outZ) noexcept
        {
            const double w0 = x * matrix.m3(), w1 = y * matrix.m7(), w2 = z * matrix.m11(), w3 = matrix.m15();
            const double w = w0 + w1 + w2 + w3;
            const double magnitude = std::abs(w0) + std::abs(w1) + std::abs(w2) + std::abs(w3);
            if (!std::isfinite(w) || !std::isfinite(magnitude) ||
                std::abs(w) <= 8.0 * std::numeric_limits<double>::epsilon() * magnitude)
                return false;
            outX = (x * matrix.m0() + y * matrix.m4() + z * matrix.m8() + matrix.m12()) / w;
            outY = (x * matrix.m1() + y * matrix.m5() + z * matrix.m9() + matrix.m13()) / w;
            outZ = (x * matrix.m2() + y * matrix.m6() + z * matrix.m10() + matrix.m14()) / w;
            return std::isfinite(outX) && std::isfinite(outY) && std::isfinite(outZ);
        }

        bool Save(double x, double y, double z, Vec3& out) noexcept
        {
            constexpr double limit = std::numeric_limits<float>::max();
            if (!(std::abs(x) <= limit && std::abs(y) <= limit && std::abs(z) <= limit))
                return false;
            out = Vec3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
            return true;
        }
    }

    bool Viewport::isValid() const noexcept
    {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(width) && std::isfinite(height) &&
            std::isfinite(minDepth) && std::isfinite(maxDepth) && width > 0.0f && height > 0.0f &&
            minDepth >= 0.0f && maxDepth <= 1.0f && minDepth < maxDepth;
    }

    bool TryProject(const Vec3& point, const Mat4& matrix, const Viewport& viewport, Vec3& out) noexcept
    {
        if (!viewport.isValid() || !Finite(point))
            return false;
        double x, y, z;
        if (!Homogeneous(point.x(), point.y(), point.z(), matrix, x, y, z))
            return false;
        return Save(viewport.x + (x + 1.0) * 0.5 * viewport.width,
            viewport.y + (1.0 - y) * 0.5 * viewport.height,
            viewport.minDepth + z * (static_cast<double>(viewport.maxDepth) - viewport.minDepth), out);
    }

    bool TryUnproject(const Vec3& screen, const Mat4& matrix, const Viewport& viewport, Vec3& out) noexcept
    {
        if (!viewport.isValid() || !Finite(screen))
            return false;
        const double x = 2.0 * (static_cast<double>(screen.x()) - viewport.x) / viewport.width - 1.0;
        const double y = 1.0 - 2.0 * (static_cast<double>(screen.y()) - viewport.y) / viewport.height;
        const double z = (static_cast<double>(screen.z()) - viewport.minDepth) /
            (static_cast<double>(viewport.maxDepth) - viewport.minDepth);
        double resultX, resultY, resultZ;
        if (!Homogeneous(x, y, z, matrix, resultX, resultY, resultZ))
            return false;
        return Save(resultX, resultY, resultZ, out);
    }
}
