#pragma once

#include <cmath>
#include <concepts>

namespace Requiem
{
	template <typename T>
	struct Vector2
	{
		T x = T{};
		T y = T{};

		constexpr Vector2& operator+=(const Vector2& other)
		{
			x += other.x;
			y += other.y;

			return *this;
		}

		constexpr Vector2& operator-=(const Vector2& other)
		{
			x -= other.x;
			y -= other.y;

			return *this;
		}

		constexpr Vector2& operator*=(T scalar)
		{
			x *= scalar;
			y *= scalar;

			return *this;
		}

		constexpr Vector2& operator/=(T scalar)
		{
			x /= scalar;
			y /= scalar;

			return *this;
		}

		constexpr bool operator==(const Vector2& other) const = default;
	};

	using Vector2f = Vector2<float>;
	using Vector2d = Vector2<double>;
	using Vector2i = Vector2<int>;

	// arithmetic
	template <typename T>
	constexpr Vector2<T> operator+(Vector2<T> left, const Vector2<T>& right)
	{
		return left += right;
	}

	template <typename T>
	constexpr Vector2<T> operator-(Vector2<T> left, const Vector2<T>& right)
	{
		return left -= right;
	}

	template <typename T>
	constexpr Vector2<T> operator-(const Vector2<T>& vector)
	{
		return { -vector.x, -vector.y };
	}

	template <typename T>
	constexpr Vector2<T> operator*(Vector2<T> vector, T scalar)
	{
		return vector *= scalar;
	}

	template <typename T>
	constexpr Vector2<T> operator*(T scalar, Vector2<T> vector)
	{
		return vector *= scalar;
	}

	template <typename T>
	constexpr Vector2<T> operator/(Vector2<T> vector, T scalar)
	{
		return vector /= scalar;
	}

	// geometry
	template <typename T>
	constexpr T dot(const Vector2<T>& left, const Vector2<T>& right)
	{
		return left.x * right.x + left.y * right.y;
	}

	template <typename T>
	constexpr Vector2<T> perpendicular(const Vector2<T>& vector)
	{
		return { -vector.y, vector.x };
	}

	template <typename T>
	constexpr T length_squared(const Vector2<T>& vector)
	{
		return dot(vector, vector);
	}

	template <std::floating_point T>
	T length(const Vector2<T>& vector)
	{
		return std::sqrt(length_squared(vector));
	}

	template <std::floating_point T>
	T distance(const Vector2<T>& from, const Vector2<T>& to)
	{
		return length(to - from);
	}

	template <std::floating_point T>
	Vector2<T> normalize(const Vector2<T>& vector)
	{
		const T vector_length = length(vector);

		// zero vector => zero vector
		if (vector_length == T{})
			return {};

		return vector / vector_length;
	}

	template <std::floating_point T>
	constexpr Vector2<T> lerp(const Vector2<T>& start, const Vector2<T>& end, T factor)
	{
		return start + (end - start) * factor;
	}
}