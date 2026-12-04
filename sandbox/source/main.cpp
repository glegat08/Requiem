#include "core/application.h"
#include "math/vector3.h"
#include "math/vector2.h"
#include "math/vector4.h"
#include "math/matrix4.h"
#include "math/matrix_transform.h"
#include "math/quaternion.h"

#include <cstdlib>
#include <exception>
#include <iostream>
#include <iomanip>

int main()
{
	std::cout << std::fixed << std::setprecision(3);

	const Requiem::Quaternionf quarter_turn = Requiem::axis_angle(Requiem::Vector3f{ 0.0f, 0.0f, 1.0f }, Requiem::radians(90.0f));
	const Requiem::Vector3f rotated = Requiem::rotate(quarter_turn, Requiem::Vector3f{ 1.0f, 0.0f, 0.0f });

	const Requiem::Quaternionf half_way = Requiem::slerp(Requiem::Quaternionf{}, quarter_turn, 0.5f);
	const Requiem::Vector3f half_rotated = Requiem::rotate(half_way, Requiem::Vector3f{ 1.0f, 0.0f, 0.0f });

	const Requiem::Quaternionf diagonal_turn = Requiem::axis_angle(Requiem::Vector3f{ 1.0f, 1.0f, 1.0f }, Requiem::radians(120.0f));
	const Requiem::Vector3f diagonal_rotated = Requiem::rotate(diagonal_turn, Requiem::Vector3f{ 1.0f, 0.0f, 0.0f });

	const Requiem::Vector4f from_matrix = Requiem::to_matrix(quarter_turn) * Requiem::Vector4f{ 1.0f, 0.0f, 0.0f, 1.0f };

	std::cout << rotated.x << ' ' << rotated.y << ' ' << rotated.z << '\n';
	std::cout << half_rotated.x << ' ' << half_rotated.y << ' ' << half_rotated.z << '\n';
	std::cout << diagonal_rotated.x << ' ' << diagonal_rotated.y << ' ' << diagonal_rotated.z << '\n';
	std::cout << from_matrix.x << ' ' << from_matrix.y << ' ' << from_matrix.z << '\n';

	try
	{
		Requiem::Application application;
		application.run();
	}
	catch (const std::exception& exception)
	{
		std::cerr << exception.what() << '\n';
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}