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