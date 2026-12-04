#include "test.h"

#include "math/matrix4.h"

namespace Requiem::Testing
{
	namespace
	{
		// columns 1 2 0 0 / 0 1 0 0 / 0 0 2 0 / 3 0 0 1
		Matrix4f sample_matrix()
		{
			Matrix4f matrix;
			matrix.columns[0] = { 1.0f, 2.0f, 0.0f, 0.0f };
			matrix.columns[2] = { 0.0f, 0.0f, 2.0f, 0.0f };
			matrix.columns[3] = { 3.0f, 0.0f, 0.0f, 1.0f };

			return matrix;
		}
	}

	REQUIEM_TEST(matrix4_identity)
	{
		const Matrix4f identity;
		const Vector4f vector{ 1.0f, 2.0f, 3.0f, 4.0f };

		REQUIEM_CHECK(identity * vector == vector);
		REQUIEM_CHECK(identity * sample_matrix() == sample_matrix());
		REQUIEM_CHECK(sample_matrix() * identity == sample_matrix());
	}

	REQUIEM_TEST(matrix4_multiply)
	{
		const Matrix4f matrix = sample_matrix();

		REQUIEM_CHECK(matrix * Vector4f{ 1.0f, 1.0f, 1.0f, 1.0f } == Vector4f{ 4.0f, 3.0f, 2.0f, 1.0f });

		// product applied to a vector => right matrix first
		const Matrix4f product = matrix * transpose(matrix);
		const Vector4f vector{ 1.0f, 2.0f, 3.0f, 4.0f };

		REQUIEM_CHECK(product * vector == matrix * (transpose(matrix) * vector));
	}

	REQUIEM_TEST(matrix4_transpose)
	{
		const Matrix4f matrix = sample_matrix();
		const Matrix4f transposed = transpose(matrix);

		REQUIEM_CHECK(transposed.columns[0] == Vector4f{ 1.0f, 0.0f, 0.0f, 3.0f });
		REQUIEM_CHECK(transposed.columns[1] == Vector4f{ 2.0f, 1.0f, 0.0f, 0.0f });
		REQUIEM_CHECK(transpose(transposed) == matrix);
	}

	REQUIEM_TEST(matrix4_inverse)
	{
		const Matrix4f matrix = sample_matrix();
		const std::optional<Matrix4f> inverted = inverse(matrix);

		REQUIEM_CHECK(inverted.has_value());

		if (!inverted)
			return;

		REQUIEM_CHECK(nearly_equal(matrix * *inverted, Matrix4f{}));
		REQUIEM_CHECK(nearly_equal(*inverted * matrix, Matrix4f{}));
	}

	REQUIEM_TEST(matrix4_inverse_singular)
	{
		Matrix4f matrix;
		matrix.columns[1] = matrix.columns[0];

		REQUIEM_CHECK(!inverse(matrix).has_value());
	}
}
