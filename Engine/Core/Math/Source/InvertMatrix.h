#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <utility>

namespace Arcspan::Math::Detail
{
    // Equilibrate rows and columns before partial pivoting. The resulting
    // pivot threshold is relative to the scale of the input, in float units.
    template <std::size_t N>
    bool InvertMatrix(const float (&input)[N][N], float (&output)[N][N]) noexcept
    {
        constexpr double pivotFloor = 8.0 * std::numeric_limits<float>::epsilon();
        double augmented[N][2 * N]{};
        double rowScale[N]{};
        double columnScale[N]{};

        for (std::size_t row = 0; row < N; ++row)
        {
            for (float value : input[row])
            {
                if (!std::isfinite(value))
                    return false;
                rowScale[row] = std::max(rowScale[row], std::abs(static_cast<double>(value)));
            }
            if (rowScale[row] == 0.0)
                return false;
            for (std::size_t column = 0; column < N; ++column)
            {
                const double scaled = input[row][column] / rowScale[row];
                augmented[row][column] = scaled;
                columnScale[column] = std::max(columnScale[column], std::abs(scaled));
            }
            augmented[row][N + row] = 1.0;
        }

        for (std::size_t column = 0; column < N; ++column)
        {
            if (columnScale[column] == 0.0)
                return false;
            for (auto& row : augmented)
                row[column] /= columnScale[column];
        }

        for (std::size_t column = 0; column < N; ++column)
        {
            std::size_t pivot = column;
            for (std::size_t row = column + 1; row < N; ++row)
            {
                if (std::abs(augmented[row][column]) > std::abs(augmented[pivot][column]))
                    pivot = row;
            }
            if (std::abs(augmented[pivot][column]) <= pivotFloor)
                return false;

            std::swap(augmented[pivot], augmented[column]);
            const double divisor = augmented[column][column];
            for (double& value : augmented[column])
                value /= divisor;

            for (std::size_t row = 0; row < N; ++row)
            {
                if (row == column)
                    continue;
                const double factor = augmented[row][column];
                for (std::size_t entry = 0; entry < 2 * N; ++entry)
                    augmented[row][entry] -= factor * augmented[column][entry];
            }
        }

        // If B = R^-1 A C^-1, then A^-1 = C^-1 B^-1 R^-1.
        for (std::size_t row = 0; row < N; ++row)
        {
            for (std::size_t column = 0; column < N; ++column)
            {
                const double value = augmented[row][N + column] / columnScale[row] / rowScale[column];
                if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max())
                    return false;
                output[row][column] = static_cast<float>(value);
            }
        }
        return true;
    }
}
