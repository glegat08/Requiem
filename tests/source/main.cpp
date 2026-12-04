#include "test.h"

#include <cstdlib>

int main()
{
	if (Requiem::Testing::run_all_tests() != 0)
		return EXIT_FAILURE;

	return EXIT_SUCCESS;
}
