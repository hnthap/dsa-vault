#ifndef DSAV_TEST_UTILS_H
#define DSAV_TEST_UTILS_H

#include <stdio.h>

#define ASSERT(test, message) do { \
    if (!(test)) { \
        printf("FAILED: %s (%s:%d)\n", message, __FILE__, __LINE__); \
        return 1; \
    } \
} while (0)

#define RUN_TEST(test_func) do { \
    printf("Running %s... ", #test_func); \
    if (test_func() == 0) { \
        printf("PASSED\n"); \
    } else { \
        return 1; \
    } \
} while (0)

#endif /* DSAV_TEST_UTILS_H */
