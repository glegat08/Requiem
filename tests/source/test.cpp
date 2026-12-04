#include "test.h"

#include <iostream>
#include <vector>

namespace Requiem::Testing
{
	namespace
	{
		struct TestCase
		{
			std::string_view name;
			TestFunction function = nullptr;
		};

		std::vector<TestCase>& registered_tests()
		{
			static std::vector<TestCase> tests;

			return tests;
		}

		int failed_check_count = 0;
	}

	TestRegistration::TestRegistration(std::string_view name, TestFunction function)
	{
		registered_tests().push_back({ name, function });
	}

	void check(bool condition, std::string_view expression, std::source_location location)
	{
		if (condition)
			return;

		++failed_check_count;
		std::cerr << location.file_name() << '(' << location.line() << "): check failed: " << expression << '\n';
	}

	int run_all_tests()
	{
		int failed_test_count = 0;

		for (const TestCase& test : registered_tests())
		{
			const int previous_failed_check_count = failed_check_count;
			test.function();

			if (failed_check_count == previous_failed_check_count)
				continue;

			++failed_test_count;
			std::cerr << "[FAILED] " << test.name << '\n';
		}

		const std::size_t test_count = registered_tests().size();
		std::cout << test_count - failed_test_count << '/' << test_count << " tests passed\n";

		return failed_test_count;
	}
}
