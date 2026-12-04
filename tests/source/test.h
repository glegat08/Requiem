#pragma once

#include "math/matrix4.h"
#include "math/quaternion.h"
#include "math/vector2.h"
#include "math/vector3.h"
#include "math/vector4.h"

#include <cmath>
#include <concepts>
#include <cstddef>
#include <source_location>
#include <string_view>

namespace Requiem::Testing
{
	using TestFunction = void (*)();

	struct TestRegistration
	{
		TestRegistration(std::string_view name, TestFunction function);
	};

	void check(bool condition, std::string_view expression, std::source_location location = std::source_location::current());
	int run_all_tests();

	// tolerance comparison
	template <std::floating_point T>
	bool nearly_equal(T left, T right, T tolerance = T{ 1e-5 })
	{
		return std::abs(left - right) <= tolerance;
	}

	template <std::floating_point T>
	bool nearly_equal(const Vector2<T>& left, const Vector2<T>& right, T tolerance = T{ 1e-5 })
	{
		return nearly_equal(left.x, right.x, tolerance) &&
			   nearly_equal(left.y, right.y, tolerance);
	}

	template <std::floating_point T>
	bool nearly_equal(const Vector3<T>& left, const Vector3<T>& right, T tolerance = T{ 1e-5 })
	{
		return nearly_equal(left.x, right.x, tolerance) &&
			   nearly_equal(left.y, right.y, tolerance) &&
			   nearly_equal(left.z, right.z, tolerance);
	}

	template <std::floating_point T>
	bool nearly_equal(const Vector4<T>& left, const Vector4<T>& right, T tolerance = T{ 1e-5 })
	{
		return nearly_equal(left.x, right.x, tolerance) &&
			   nearly_equal(left.y, right.y, tolerance) &&
			   nearly_equal(left.z, right.z, tolerance) &&
			   nearly_equal(left.w, right.w, tolerance);
	}

	template <std::floating_point T>
	bool nearly_equal(const Matrix4<T>& left, const Matrix4<T>& right, T tolerance = T{ 1e-5 })
	{
		for (std::size_t index = 0; index < 4; ++index)
			if (!nearly_equal(left.columns[index], right.columns[index], tolerance))
				return false;

		return true;
	}

	template <std::floating_point T>
	bool nearly_equal(const Quaternion<T>& left, const Quaternion<T>& right, T tolerance = T{ 1e-5 })
	{
		return nearly_equal(left.x, right.x, tolerance) &&
			   nearly_equal(left.y, right.y, tolerance) &&
			   nearly_equal(left.z, right.z, tolerance) &&
			   nearly_equal(left.w, right.w, tolerance);
	}
}

// test function registered before main
#define REQUIEM_TEST(name) \
	static void name(); \
	static const Requiem::Testing::TestRegistration name##_registration(#name, name); \
	static void name()

// failed condition => file, line and expression printed
#define REQUIEM_CHECK(...) Requiem::Testing::check(static_cast<bool>(__VA_ARGS__), #__VA_ARGS__)
