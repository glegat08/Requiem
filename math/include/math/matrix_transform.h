#pragma once

#include "math/matrix4.h"
#include "math/vector3.h"

#include <cmath>
#include <concepts>
#include <numbers>

namespace Requiem
{
	// angles
	template <std::floating_point T>
	constexpr T radians(T degrees)
	{
		return degrees * std::numbers::pi_v<T> / T{ 180 };
	}

	template <std::floating_point T>
	constexpr T degrees(T radians)
	{
		return radians * T{ 180 } / std::numbers::pi_v<T>;
	}

	// model
	template <typename T>
	constexpr Matrix4<T> translation(const Vector3<T>& offset)
	{
		Matrix4<T> result;
		result.columns[3] = { offset.x, offset.y, offset.z, T{1} };

		return result;
	}

	template <typename T>
	constexpr Matrix4<T> scale(const Vector3<T>& factors)
	{
		Matrix4<T> result;
		result.columns[0].x = factors.x;
		result.columns[1].y = factors.y;
		result.columns[2].z = factors.z;

		return result;
	}

	template <std::floating_point T>
	Matrix4<T> rotation_x(T angle)
	{
		const T cosine = std::cos(angle);
		const T sine = std::sin(angle);

		Matrix4<T> result;
		result.columns[1] = { T{}, cosine, sine, T{} };
		result.columns[2] = { T{}, -sine, cosine, T{} };

		return result;
	}

	template <std::floating_point T>
	Matrix4<T> rotation_y(T angle)
	{
		const T cosine = std::cos(angle);
		const T sine = std::sin(angle);

		Matrix4<T> result;
		result.columns[0] = { cosine, T{}, -sine, T{} };
		result.columns[2] = { sine, T{}, cosine, T{} };

		return result;
	}

	template <std::floating_point T>
	Matrix4<T> rotation_z(T angle)
	{
		const T cosine = std::cos(angle);
		const T sine = std::sin(angle);

		Matrix4<T> result;
		result.columns[0] = { cosine, sine, T{}, T{} };
		result.columns[1] = { -sine, cosine, T{}, T{} };

		return result;
	}

	// camera
	template <std::floating_point T>
	Matrix4<T> look_at(const Vector3<T>& eye, const Vector3<T>& target, const Vector3<T>& up)
	{
		const Vector3<T> forward = normalize(target - eye);
		const Vector3<T> right = normalize(cross(forward, up));
		const Vector3<T> camera_up = cross(right, forward);

		Matrix4<T> result;
		result.columns[0] = { right.x, camera_up.x, -forward.x, T{} };
		result.columns[1] = { right.y, camera_up.y, -forward.y, T{} };
		result.columns[2] = { right.z, camera_up.z, -forward.z, T{} };
		result.columns[3] = { -dot(right, eye), -dot(camera_up, eye), dot(forward, eye), T{1} };

		return result;
	}

	template <std::floating_point T>
	Matrix4<T> perspective(T vertical_FOV, T aspect_ratio, T near_plane, T far_plane)
	{
		const T focal_length = T{ 1 } / std::tan(vertical_FOV / T{ 2 });
		const T depth_range = near_plane - far_plane;

		Matrix4<T> result;
		result.columns[0] = { focal_length / aspect_ratio, T{}, T{}, T{} };
		result.columns[1] = { T{}, -focal_length, T{}, T{} };
		result.columns[2] = { T{}, T{}, far_plane / depth_range, T{-1} };
		result.columns[3] = { T{}, T{}, near_plane * far_plane / depth_range, T{} };

		return result;
	}
}