#pragma once

#include "math/matrix4.h"
#include "math/vector3.h"

#include <cmath>
#include <concepts>

namespace Requiem
{
	template <std::floating_point T>
	struct Quaternion
	{
		T x = T{};
		T y = T{};
		T z = T{};
		T w = T{ 1 };

		constexpr bool operator==(const Quaternion& other) const = default;
	};

	using Quaternionf = Quaternion<float>;
	using Quaterniond = Quaternion<double>;

	// construction
	template <std::floating_point T>
	Quaternion<T> axis_angle(const Vector3<T>& axis, T angle)
	{
		const Vector3<T> unit_axis = normalize(axis);
		const T half_angle = angle / T{ 2 };
		const T sine = std::sin(half_angle);

		return { unit_axis.x * sine, unit_axis.y * sine, unit_axis.z * sine, std::cos(half_angle) };
	}

	// arithmetic
	template <std::floating_point T>
	constexpr Quaternion<T> operator+(const Quaternion<T>& left, const Quaternion<T>& right)
	{
		return { left.x + right.x, left.y + right.y, left.z + right.z, left.w + right.w };
	}

	template <std::floating_point T>
	constexpr Quaternion<T> operator-(const Quaternion<T>& quaternion)
	{
		return { -quaternion.x, -quaternion.y, -quaternion.z, -quaternion.w };
	}

	template <std::floating_point T>
	constexpr Quaternion<T> operator*(const Quaternion<T>& quaternion, T scalar)
	{
		return { quaternion.x * scalar, quaternion.y * scalar, quaternion.z * scalar, quaternion.w * scalar };
	}

	template <std::floating_point T>
	constexpr Quaternion<T> operator*(const Quaternion<T>& left, const Quaternion<T>& right)
	{
		return
		{
			left.w * right.x + left.x * right.w + left.y * right.z - left.z * right.y,
			left.w * right.y - left.x * right.z + left.y * right.w + left.z * right.x,
			left.w * right.z + left.x * right.y - left.y * right.x + left.z * right.w,
			left.w * right.w - left.x * right.x - left.y * right.y - left.z * right.z
		};
	}

	// geometry
	template <std::floating_point T>
	constexpr T dot(const Quaternion<T>& left, const Quaternion<T>& right)
	{
		return left.x * right.x + left.y * right.y + left.z * right.z + left.w * right.w;
	}

	template <std::floating_point T>
	T length(const Quaternion<T>& quaternion)
	{
		return std::sqrt(dot(quaternion, quaternion));
	}

	template <std::floating_point T>
	Quaternion<T> normalize(const Quaternion<T>& quaternion)
	{
		const T quaternion_length = length(quaternion);

		// zero quaternion => identity
		if (quaternion_length == T{})
			return {};

		return quaternion * (T{ 1 } / quaternion_length);
	}
	
	template <std::floating_point T>
	constexpr Quaternion<T> conjugate(const Quaternion<T>& quaternion)
	{
		return { -quaternion.x, -quaternion.y, -quaternion.z, quaternion.w };
	}

	// rotation
	template <std::floating_point T>
	constexpr Vector3<T> rotate(const Quaternion<T>& rotation, const Vector3<T>& vector)
	{
		const Vector3<T> axis_part{ rotation.x, rotation.y, rotation.z };
		const Vector3<T> twice_cross = T{ 2 } * cross(axis_part, vector);

		return vector + rotation.w * twice_cross + cross(axis_part, twice_cross);
	}

	template <std::floating_point T>
	constexpr Matrix4<T> to_matrix(const Quaternion<T>& rotation)
	{
		const T x = rotation.x;
		const T y = rotation.y;
		const T z = rotation.z;
		const T w = rotation.w;

		Matrix4<T> result;
		result.columns[0] = { T{ 1 } - T{ 2 } * (y * y + z * z), T{ 2 } * (x * y + w * z), T{ 2 } * (x * z - w * y), T{} };
		result.columns[1] = { T{ 2 } * (x * y - w * z), T{ 1 } - T{ 2 } * (x * x + z * z), T{ 2 } * (y * z + w * x), T{} };
		result.columns[2] = { T{ 2 } * (x * z + w * y), T{ 2 } * (y * z - w * x), T{ 1 } - T{ 2 } * (x * x + y * y), T{} };

		return result;
	}

	// interpolation
	template <std::floating_point T>
	Quaternion<T> slerp(const Quaternion<T>& start, const Quaternion<T>& end, T factor)
	{
		constexpr T NEARLY_PARALLEL = T{ 0.9995 };

		T cosine = dot(start, end);
		Quaternion<T> target = end;

		// opposite signs => shortest path
		if (cosine < T{})
		{
			target = -end;
			cosine = -cosine;
		}

		// nearly identical => linear interpolation
		if (cosine > NEARLY_PARALLEL)
			return normalize(start * (T{ 1 } - factor) + target * factor);

		const T angle = std::acos(cosine);
		const T sine = std::sin(angle);
		const T start_weight = std::sin((T{ 1 } - factor) * angle) / sine;
		const T end_weight = std::sin(factor * angle) / sine;

		return start * start_weight + target * end_weight;
	}
}