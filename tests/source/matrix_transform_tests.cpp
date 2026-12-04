#include "test.h"

#include "math/matrix_transform.h"

#include <numbers>

namespace Requiem::Testing
{
	REQUIEM_TEST(angle_conversion)
	{
		REQUIEM_CHECK(nearly_equal(radians(180.0f), std::numbers::pi_v<float>));
		REQUIEM_CHECK(nearly_equal(degrees(std::numbers::pi_v<float> / 2.0f), 90.0f));
	}

	REQUIEM_TEST(translation_and_scale)
	{
		const Vector4f point{ 1.0f, 2.0f, 3.0f, 1.0f };
		const Vector4f direction{ 1.0f, 2.0f, 3.0f, 0.0f };
		const Matrix4f moved = translation(Vector3f{ 10.0f, 20.0f, 30.0f });

		REQUIEM_CHECK(moved * point == Vector4f{ 11.0f, 22.0f, 33.0f, 1.0f });
		REQUIEM_CHECK(moved * direction == direction);
		REQUIEM_CHECK(scale(Vector3f{ 2.0f, 3.0f, 4.0f }) * point == Vector4f{ 2.0f, 6.0f, 12.0f, 1.0f });
	}

	REQUIEM_TEST(rotations)
	{
		const float QUARTER_TURN = radians(90.0f);

		// counterclockwise when looking down the axis
		REQUIEM_CHECK(nearly_equal(rotation_x(QUARTER_TURN) * Vector4f{ 0.0f, 1.0f, 0.0f, 0.0f }, Vector4f{ 0.0f, 0.0f, 1.0f, 0.0f }));
		REQUIEM_CHECK(nearly_equal(rotation_y(QUARTER_TURN) * Vector4f{ 0.0f, 0.0f, 1.0f, 0.0f }, Vector4f{ 1.0f, 0.0f, 0.0f, 0.0f }));
		REQUIEM_CHECK(nearly_equal(rotation_z(QUARTER_TURN) * Vector4f{ 1.0f, 0.0f, 0.0f, 0.0f }, Vector4f{ 0.0f, 1.0f, 0.0f, 0.0f }));
	}

	REQUIEM_TEST(model_order)
	{
		// scale, then rotation, then translation
		const Matrix4f model = translation(Vector3f{ 10.0f, 0.0f, 0.0f }) * rotation_z(radians(90.0f)) * scale(Vector3f{ 2.0f, 2.0f, 2.0f });

		REQUIEM_CHECK(nearly_equal(model * Vector4f{ 1.0f, 0.0f, 0.0f, 1.0f }, Vector4f{ 10.0f, 2.0f, 0.0f, 1.0f }));
	}

	REQUIEM_TEST(look_at_camera)
	{
		const Vector3f eye{ 0.0f, 0.0f, 5.0f };
		const Matrix4f view = look_at(eye, Vector3f{}, Vector3f{ 0.0f, 1.0f, 0.0f });

		// eye => origin, target => -z
		REQUIEM_CHECK(nearly_equal(view * to_vector4(eye, 1.0f), Vector4f{ 0.0f, 0.0f, 0.0f, 1.0f }));
		REQUIEM_CHECK(nearly_equal(view * Vector4f{ 0.0f, 0.0f, 0.0f, 1.0f }, Vector4f{ 0.0f, 0.0f, -5.0f, 1.0f }));
		REQUIEM_CHECK(nearly_equal(view * Vector4f{ 1.0f, 0.0f, 0.0f, 1.0f }, Vector4f{ 1.0f, 0.0f, -5.0f, 1.0f }));
	}

	REQUIEM_TEST(perspective_projection)
	{
		const float NEAR_PLANE = 0.1f;
		const float FAR_PLANE = 100.0f;
		const Matrix4f projection = perspective(radians(90.0f), 1.0f, NEAR_PLANE, FAR_PLANE);

		const Vector4f near_point = projection * Vector4f{ 0.0f, 0.0f, -NEAR_PLANE, 1.0f };
		const Vector4f far_point = projection * Vector4f{ 0.0f, 0.0f, -FAR_PLANE, 1.0f };
		const Vector4f top_point = projection * Vector4f{ 0.0f, 1.0f, -1.0f, 1.0f };

		// near => depth 0, far => depth 1, up => negative y
		REQUIEM_CHECK(nearly_equal(near_point.z / near_point.w, 0.0f));
		REQUIEM_CHECK(nearly_equal(far_point.z / far_point.w, 1.0f));
		REQUIEM_CHECK(nearly_equal(top_point.y / top_point.w, -1.0f));
	}
}
