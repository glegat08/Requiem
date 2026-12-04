#pragma once

#include "math/vector3.h"

#include <cmath>
#include <concepts>
#include <cassert>
#include <cstddef>

namespace Requiem
{
	template <typename T>
	struct Vector4
	{
		T x = T{};
		T y = T{};
		T z = T{};
		T w = T{};

		constexpr T& operator[](std::size_t index)
		{
			assert(index < 4);

			switch (index)
			{
			case 0:
				return x;
			case 1:
				return y;
			case 2:
				return z;
			default:
				return w;
			}
		}

		constexpr const T& operator[](std::size_t index) const
		{
			assert(index < 4);

			switch (index)
			{
			case 0:
				return x;
			case 1:
				return y;
			case 2:
				return z;
			default:
				return w;
			}
		}

		constexpr Vector4& operator+=(const Vector4& other)
		{
			x += other.x;
			y += other.y;
			z += other.z;
			w += other.w;

			return *this;
		}

		constexpr Vector4& operator-=(const Vector4& other)
		{
			x -= other.x;
			y -= other.y;
			z -= other.z;
			w -= other.w;

			return *this;
		}

		constexpr Vector4& operator*=(T scalar)
		{
			x *= scalar;
			y *= scalar;
			z *= scalar;
			w *= scalar;

			return *this;
		}

		constexpr Vector4& operator/=(T scalar)
		{
			x /= scalar;
			y /= scalar;
			z /= scalar;
			w /= scalar;

			return *this;
		}

		constexpr bool operator==(const Vector4& other) const = default;
	};

	using Vector4f = Vector4<float>;
	using Vector4d = Vector4<double>;

	// arithmetic
	template <typename T>
	constexpr Vector4<T> operator+(Vector4<T> left, const Vector4<T>& right)
	{
		return left += right;
	}

	template <typename T>
	constexpr Vector4<T> operator-(Vector4<T> left, const Vector4<T>& right)
	{
		return left -= right;
	}

	template <typename T>
	constexpr Vector4<T> operator-(const Vector4<T>& vector)
	{
		return { -vector.x, -vector.y, -vector.z, -vector.w };
	}

	template <typename T>
	constexpr Vector4<T> operator*(Vector4<T> vector, T scalar)
	{
		return vector *= scalar;
	}
	
	template <typename T>
	constexpr Vector4<T> operator*(T scalar, Vector4<T> vector)
	{
		return vector *= scalar;
	}

	template <typename T>
	constexpr Vector4<T> operator/(Vector4<T> vector, T scalar)
	{
		return vector /= scalar;
	}

	// geometry
	template <typename T>
	constexpr T dot(const Vector4<T>& left, const Vector4<T>& right)
	{
		return left.x * right.x + left.y * right.y + left.z * right.z + left.w * right.w;
	}

	template <typename T>
	constexpr T length_squared(const Vector4<T>& vector)
	{
		return dot(vector, vector);
	}

	template <std::floating_point T>
	T length(const Vector4<T>& vector)
	{
		return std::sqrt(length_squared(vector));
	}

	template <std::floating_point T>
	Vector4<T> normalize(const Vector4<T>& vector)
	{
		const T vector_length = length(vector);

		// zero vector => zero vector
		if (vector_length == T{})
			return {};

		return vector / vector_length;
	}

	template <std::floating_point T>
	constexpr Vector4<T> lerp(const Vector4<T>& start, const Vector4<T>& end, T factor)
	{
		return start + (end - start) * factor;
	}

	// conversion
	template <typename T>
	constexpr Vector4<T> to_vector4(const Vector3<T>& vector, T w)
	{
		return { vector.x, vector.y, vector.z, w };
	}

	template <typename T>
	constexpr Vector3<T> to_vector3(const Vector4<T>& vector)
	{
		return { vector.x, vector.y, vector.z };
	}
}