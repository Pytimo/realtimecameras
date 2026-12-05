#include "rtc_test.h"

#include <cstdio>

int main()
{
    int failedTests = 0;
    for (auto const& test : rtc_test::registry())
    {
        int const failuresBefore = rtc_test::failureCount();
        std::printf("[ RUN  ] %s\n", test.name);
        test.body();
        bool const passed = rtc_test::failureCount() == failuresBefore;
        std::printf("[ %s ] %s\n", passed ? " OK " : "FAIL", test.name);
        failedTests += passed ? 0 : 1;
    }

    std::printf("\n%zu tests, %d failed\n", rtc_test::registry().size(), failedTests);
    return failedTests == 0 ? 0 : 1;
}
