#pragma once

#include "vector4.h"

#include <array>
#include <cstddef>
#include <cmath>
#include <concepts>
#include <optional>
#include <utility>

namespace Requiem
{
	template <typename T>
	struct Matrix4
	{
		std::array<Vector4<T>, 4> columns =
		{
			Vector4<T>{ T{ 1 }, T{}, T{}, T{} },
			Vector4<T>{ T{}, T{ 1 }, T{}, T{} },
			Vector4<T>{ T{}, T{}, T{ 1 }, T{} },
			Vector4<T>{ T{}, T{}, T{}, T{ 1 } }
		};

		constexpr bool operator==(const Matrix4& other) const = default;
	};

	using Matrix4f = Matrix4<float>;
	using Matrix4d = Matrix4<double>;

	// gpu upload layout
	static_assert(sizeof(Matrix4f) == 16 * sizeof(float));

	// arithmetic
	template <typename T>
	constexpr Vector4<T> operator*(const Matrix4<T>& matrix, const Vector4<T>& vector)
	{
		return matrix.columns[0] * vector.x +
			   matrix.columns[1] * vector.y +
			   matrix.columns[2] * vector.z +
			   matrix.columns[3] * vector.w;
	}

	template <typename T>
	constexpr Matrix4<T> operator*(const Matrix4<T>& left, const Matrix4<T>& right)
	{
		Matrix4<T> result;

		for (std::size_t index = 0; index < 4; ++index)
			result.columns[index] = left * right.columns[index];

		return result;
	}

	// geometry
	template <typename T>
	constexpr Matrix4<T> transpose(const Matrix4<T>& matrix)
	{
		const std::array<Vector4<T>, 4>& columns = matrix.columns;

		return
		{
			{
				Vector4<T>{ columns[0].x, columns[1].x, columns[2].x, columns[3].x },
				Vector4<T>{ columns[0].y, columns[1].y, columns[2].y, columns[3].y },
				Vector4<T>{ columns[0].z, columns[1].z, columns[2].z, columns[3].z },
				Vector4<T>{ columns[0].w, columns[1].w, columns[2].w, columns[3].w }
			}
		};
	}

	template <std::floating_point T>
	std::optional<Matrix4<T>> inverse(const Matrix4<T>& matrix)
	{
		constexpr std::size_t SIZE = 4;

		// augmented matrix [ matrix | indentity ], stored row by row
		std::array<std::array<T, 2 * SIZE>, SIZE> rows{};

		for (std::size_t row = 0; row < SIZE; ++row)
		{
			for (std::size_t column = 0; column < SIZE; ++column)
				rows[row][column] = matrix.columns[column][row];

			rows[row][SIZE + row] = T{ 1 };
		}

		for (std::size_t pivot = 0; pivot < SIZE; ++pivot)
		{
			// row with the largest value in the pivot column
			std::size_t best_row = pivot;

			for (std::size_t row = pivot + 1; row < SIZE; ++row)
				if (std::abs(rows[row][pivot]) > std::abs(rows[best_row][pivot]))
					best_row = row;

			// zero column => not invertible
			if (rows[best_row][pivot] == T{})
				return std::nullopt;

			std::swap(rows[pivot], rows[best_row]);

			// pivot row divided by the pivot
			const T pivot_value = rows[pivot][pivot];

			for (T& value : rows[pivot])
				value /= pivot_value;

			// pivot column cleared in every other now
			for (std::size_t row = 0; row < SIZE; ++row)
			{
				if (row == pivot)
					continue;

				const T factor = rows[row][pivot];

				for (std::size_t column = 0; column < 2 * SIZE; ++column)
					rows[row][column] -= factor * rows[pivot][column];
			}
		}

		// right half => inverse
		Matrix4<T> result;

		for (std::size_t row = 0; row < SIZE; ++row)
			for (std::size_t column = 0; column < SIZE; ++column)
				result.columns[column][row] = rows[row][SIZE + column];

		return result;
	}
}