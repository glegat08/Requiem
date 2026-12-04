#include "test.h"

#include "math/matrix_transform.h"
#include "math/quaternion.h"

namespace Requiem::Testing
{
	namespace
	{
		const Vector3f X_AXIS{ 1.0f, 0.0f, 0.0f };
		const Vector3f Y_AXIS{ 0.0f, 1.0f, 0.0f };
		const Vector3f Z_AXIS{ 0.0f, 0.0f, 1.0f };
	}

	REQUIEM_TEST(quaternion_identity)
	{
		const Quaternionf identity;
		const Vector3f point{ 1.0f, 2.0f, 3.0f };

		REQUIEM_CHECK(rotate(identity, point) == point);
		REQUIEM_CHECK(to_matrix(identity) == Matrix4f{});
	}

	REQUIEM_TEST(quaternion_arithmetic)
	{
		const Quaternionf left{ 1.0f, 2.0f, 3.0f, 4.0f };
		const Quaternionf right{ 4.0f, 3.0f, 2.0f, 1.0f };

		REQUIEM_CHECK(left + right == Quaternionf{ 5.0f, 5.0f, 5.0f, 5.0f });
		REQUIEM_CHECK(-left == Quaternionf{ -1.0f, -2.0f, -3.0f, -4.0f });
		REQUIEM_CHECK(left * 2.0f == Quaternionf{ 2.0f, 4.0f, 6.0f, 8.0f });
		REQUIEM_CHECK(dot(left, right) == 20.0f);
		REQUIEM_CHECK(nearly_equal(length(Quaternionf{ 1.0f, 1.0f, 1.0f, 1.0f }), 2.0f));
		REQUIEM_CHECK(nearly_equal(normalize(Quaternionf{ 0.0f, 0.0f, 0.0f, 2.0f }), Quaternionf{}));
		REQUIEM_CHECK(normalize(Quaternionf{ 0.0f, 0.0f, 0.0f, 0.0f }) == Quaternionf{});
	}

	REQUIEM_TEST(quaternion_axis_angle)
	{
		const Quaternionf quarter_turn = axis_angle(Z_AXIS, radians(90.0f));

		REQUIEM_CHECK(nearly_equal(length(quarter_turn), 1.0f));
		REQUIEM_CHECK(nearly_equal(rotate(quarter_turn, X_AXIS), Y_AXIS));

		// axis length ignored
		REQUIEM_CHECK(nearly_equal(axis_angle(Z_AXIS * 5.0f, radians(90.0f)), quarter_turn));
	}

	REQUIEM_TEST(quaternion_product)
	{
		const Quaternionf around_x = axis_angle(X_AXIS, radians(90.0f));
		const Quaternionf around_z = axis_angle(Z_AXIS, radians(90.0f));
		const Vector3f point{ 1.0f, 2.0f, 3.0f };

		// right quaternion applied first
		REQUIEM_CHECK(nearly_equal(rotate(around_z * around_x, point), rotate(around_z, rotate(around_x, point))));
		REQUIEM_CHECK(!nearly_equal(rotate(around_z * around_x, point), rotate(around_x * around_z, point)));
	}

	REQUIEM_TEST(quaternion_conjugate)
	{
		const Quaternionf rotation = axis_angle(Vector3f{ 1.0f, 1.0f, 0.0f }, radians(60.0f));
		const Vector3f point{ 1.0f, 2.0f, 3.0f };

		REQUIEM_CHECK(conjugate(Quaternionf{ 1.0f, 2.0f, 3.0f, 4.0f }) == Quaternionf{ -1.0f, -2.0f, -3.0f, 4.0f });
		REQUIEM_CHECK(nearly_equal(rotate(conjugate(rotation), rotate(rotation, point)), point));
		REQUIEM_CHECK(nearly_equal(rotation * conjugate(rotation), Quaternionf{}));
	}

	REQUIEM_TEST(quaternion_to_matrix)
	{
		const Quaternionf rotation = axis_angle(Vector3f{ 1.0f, 2.0f, 3.0f }, radians(40.0f));
		const Vector3f point{ 1.0f, 2.0f, 3.0f };

		REQUIEM_CHECK(nearly_equal(to_vector3(to_matrix(rotation) * to_vector4(point, 1.0f)), rotate(rotation, point)));
		REQUIEM_CHECK(nearly_equal(to_matrix(axis_angle(Y_AXIS, radians(30.0f))), rotation_y(radians(30.0f))));
	}

	REQUIEM_TEST(quaternion_slerp)
	{
		const Quaternionf start;
		const Quaternionf end = axis_angle(Z_AXIS, radians(90.0f));

		REQUIEM_CHECK(nearly_equal(slerp(start, end, 0.0f), start));
		REQUIEM_CHECK(nearly_equal(slerp(start, end, 1.0f), end));
		REQUIEM_CHECK(nearly_equal(slerp(start, end, 0.5f), axis_angle(Z_AXIS, radians(45.0f))));

		// opposite sign => same rotation, shortest path kept
		REQUIEM_CHECK(nearly_equal(slerp(start, -end, 0.5f), axis_angle(Z_AXIS, radians(45.0f))));

		// nearly identical => still unit length
		REQUIEM_CHECK(nearly_equal(length(slerp(start, axis_angle(Z_AXIS, radians(1.0f)), 0.5f)), 1.0f));
	}
}
