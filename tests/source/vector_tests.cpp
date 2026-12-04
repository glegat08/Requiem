#include "test.h"

#include "math/vector2.h"
#include "math/vector3.h"
#include "math/vector4.h"

namespace Requiem::Testing
{
	// vector2
	REQUIEM_TEST(vector2_arithmetic)
	{
		const Vector2f left{ 1.0f, 2.0f };
		const Vector2f right{ 3.0f, 5.0f };

		REQUIEM_CHECK(left + right == Vector2f{ 4.0f, 7.0f });
		REQUIEM_CHECK(right - left == Vector2f{ 2.0f, 3.0f });
		REQUIEM_CHECK(-left == Vector2f{ -1.0f, -2.0f });
		REQUIEM_CHECK(left * 2.0f == Vector2f{ 2.0f, 4.0f });
		REQUIEM_CHECK(2.0f * left == Vector2f{ 2.0f, 4.0f });
		REQUIEM_CHECK(right / 2.0f == Vector2f{ 1.5f, 2.5f });
	}

	REQUIEM_TEST(vector2_geometry)
	{
		const Vector2f vector{ 3.0f, 4.0f };

		REQUIEM_CHECK(dot(vector, Vector2f{ 1.0f, 2.0f }) == 11.0f);
		REQUIEM_CHECK(perpendicular(vector) == Vector2f{ -4.0f, 3.0f });
		REQUIEM_CHECK(dot(vector, perpendicular(vector)) == 0.0f);
		REQUIEM_CHECK(length_squared(vector) == 25.0f);
		REQUIEM_CHECK(nearly_equal(length(vector), 5.0f));
		REQUIEM_CHECK(nearly_equal(distance(Vector2f{ 1.0f, 1.0f }, Vector2f{ 4.0f, 5.0f }), 5.0f));
		REQUIEM_CHECK(nearly_equal(normalize(vector), Vector2f{ 0.6f, 0.8f }));
		REQUIEM_CHECK(normalize(Vector2f{}) == Vector2f{});
		REQUIEM_CHECK(nearly_equal(lerp(Vector2f{}, vector, 0.5f), Vector2f{ 1.5f, 2.0f }));
	}

	// vector3
	REQUIEM_TEST(vector3_arithmetic)
	{
		const Vector3f left{ 1.0f, 2.0f, 3.0f };
		const Vector3f right{ 4.0f, 6.0f, 8.0f };

		REQUIEM_CHECK(left + right == Vector3f{ 5.0f, 8.0f, 11.0f });
		REQUIEM_CHECK(right - left == Vector3f{ 3.0f, 4.0f, 5.0f });
		REQUIEM_CHECK(-left == Vector3f{ -1.0f, -2.0f, -3.0f });
		REQUIEM_CHECK(left * 2.0f == Vector3f{ 2.0f, 4.0f, 6.0f });
		REQUIEM_CHECK(2.0f * left == Vector3f{ 2.0f, 4.0f, 6.0f });
		REQUIEM_CHECK(right / 2.0f == Vector3f{ 2.0f, 3.0f, 4.0f });
	}

	REQUIEM_TEST(vector3_geometry)
	{
		const Vector3f x_axis{ 1.0f, 0.0f, 0.0f };
		const Vector3f y_axis{ 0.0f, 1.0f, 0.0f };
		const Vector3f z_axis{ 0.0f, 0.0f, 1.0f };
		const Vector3f vector{ 2.0f, 3.0f, 6.0f };

		REQUIEM_CHECK(dot(vector, Vector3f{ 1.0f, 1.0f, 1.0f }) == 11.0f);
		REQUIEM_CHECK(cross(x_axis, y_axis) == z_axis);
		REQUIEM_CHECK(cross(y_axis, x_axis) == -z_axis);
		REQUIEM_CHECK(length_squared(vector) == 49.0f);
		REQUIEM_CHECK(nearly_equal(length(vector), 7.0f));
		REQUIEM_CHECK(nearly_equal(distance(x_axis, x_axis + vector), 7.0f));
		REQUIEM_CHECK(nearly_equal(normalize(vector), Vector3f{ 2.0f / 7.0f, 3.0f / 7.0f, 6.0f / 7.0f }));
		REQUIEM_CHECK(normalize(Vector3f{}) == Vector3f{});
		REQUIEM_CHECK(nearly_equal(lerp(x_axis, y_axis, 0.25f), Vector3f{ 0.75f, 0.25f, 0.0f }));
	}

	// vector4
	REQUIEM_TEST(vector4_arithmetic)
	{
		const Vector4f left{ 1.0f, 2.0f, 3.0f, 4.0f };
		const Vector4f right{ 2.0f, 4.0f, 6.0f, 8.0f };

		REQUIEM_CHECK(left + right == Vector4f{ 3.0f, 6.0f, 9.0f, 12.0f });
		REQUIEM_CHECK(right - left == Vector4f{ 1.0f, 2.0f, 3.0f, 4.0f });
		REQUIEM_CHECK(-left == Vector4f{ -1.0f, -2.0f, -3.0f, -4.0f });
		REQUIEM_CHECK(left * 2.0f == right);
		REQUIEM_CHECK(2.0f * left == right);
		REQUIEM_CHECK(right / 2.0f == left);
	}

	REQUIEM_TEST(vector4_access)
	{
		Vector4f vector{ 1.0f, 2.0f, 3.0f, 4.0f };
		vector[2] = 7.0f;

		REQUIEM_CHECK(vector[0] == 1.0f);
		REQUIEM_CHECK(vector[1] == 2.0f);
		REQUIEM_CHECK(vector[2] == 7.0f);
		REQUIEM_CHECK(vector[3] == 4.0f);
	}

	REQUIEM_TEST(vector4_geometry)
	{
		const Vector4f vector{ 1.0f, 1.0f, 1.0f, 1.0f };

		REQUIEM_CHECK(dot(vector, Vector4f{ 1.0f, 2.0f, 3.0f, 4.0f }) == 10.0f);
		REQUIEM_CHECK(length_squared(vector) == 4.0f);
		REQUIEM_CHECK(nearly_equal(length(vector), 2.0f));
		REQUIEM_CHECK(nearly_equal(normalize(vector), Vector4f{ 0.5f, 0.5f, 0.5f, 0.5f }));
		REQUIEM_CHECK(normalize(Vector4f{}) == Vector4f{});
		REQUIEM_CHECK(nearly_equal(lerp(Vector4f{}, vector, 0.5f), vector * 0.5f));
	}

	REQUIEM_TEST(vector4_conversion)
	{
		const Vector3f point{ 1.0f, 2.0f, 3.0f };

		REQUIEM_CHECK(to_vector4(point, 1.0f) == Vector4f{ 1.0f, 2.0f, 3.0f, 1.0f });
		REQUIEM_CHECK(to_vector3(to_vector4(point, 0.0f)) == point);
	}
}
