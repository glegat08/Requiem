#pragma once

#include <cmath>
#include <concepts>

namespace Requiem
{
	template<typename T>
	struct Vector3
	{
		T x = T{};
		T y = T{};
		T z = T{};

		constexpr Vector3& operator+=(const Vector3& other)
		{
			x += other.x;
			y += other.y;
			z += other.z;

			return *this;
		}

		constexpr Vector3& operator-=(const Vector3& other)
		{
			x -= other.x;
			y -= other.y;
			z -= other.z;

			return *this;
		}

		constexpr Vector3& operator*=(T scalar)
		{
			x *= scalar;
			y *= scalar;
			z *= scalar;

			return *this;
		}

		constexpr Vector3& operator/=(T scalar)
		{
			x /= scalar;
			y /= scalar;
			z /= scalar;

			return *this;
		}

		constexpr bool operator==(const Vector3& other) const = default;
	};

	using Vector3f = Vector3<float>;
	using Vector3d = Vector3<double>;

	// arithmetic
	template <typename T>
	constexpr Vector3<T> operator+(Vector3<T> left, const Vector3<T>& right)
	{
		return left += right;
	}

	template <typename T>
	constexpr Vector3<T> operator-(Vector3<T> left, const Vector3<T>& right)
	{
		return left -= right;
	}

	template <typename T>
	constexpr Vector3<T> operator-(const Vector3<T>& vector)
	{
		return { -vector.x, -vector.y, -vector.z };
	}

	template <typename T>
	constexpr Vector3<T> operator*(Vector3<T> vector, T scalar)
	{
		return vector *= scalar;
	}

	template <typename T>
	constexpr Vector3<T> operator*(T scalar, Vector3<T> vector)
	{
		return vector *= scalar;
	}

	template <typename T>
	constexpr Vector3<T> operator/(Vector3<T> vector, T scalar)
	{
		return vector /= scalar;
	}

	// geometry
	template <typename T>
	constexpr T dot(const Vector3<T>& left, const Vector3<T>& right)
	{
		return left.x * right.x + left.y * right.y + left.z * right.z;
	}

	template <typename T>
	constexpr Vector3<T> cross(const Vector3<T>& left, const Vector3<T>& right)
	{
		return
		{
			left.y * right.z - left.z * right.y,
			left.z * right.x - left.x * right.z,
			left.x * right.y - left.y * right.x
		};
	}

	template <typename T>
	constexpr T length_squared(const Vector3<T>& vector)
	{
		return dot(vector, vector);
	}

	template <std::floating_point T>
	T length(const Vector3<T>& vector)
	{
		return std::sqrt(length_squared(vector));
	}

	template <std::floating_point T>
	T distance(const Vector3<T>& from, const Vector3<T>& to)
	{
		return length(to - from);
	}

	template <std::floating_point T>
	Vector3<T> normalize(const Vector3<T>& vector)
	{
		const T vector_length = length(vector);

		// zero vector => zero vector
		if (vector_length == T{})
			return {};

		return vector / vector_length;
	}

	template <std::floating_point T>
	constexpr Vector3<T> lerp(const Vector3<T>& start, const Vector3<T>& end, T factor)
	{
		return start + (end - start) * factor;
	}
}