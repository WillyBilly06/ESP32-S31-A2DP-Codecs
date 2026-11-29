/* Host checks fail normally rather than aborting into a Windows error dialog.
 * Always evaluate the condition, including in builds with NDEBUG defined. */
#ifndef LHDC_TEST_CHECK_H
#define LHDC_TEST_CHECK_H
#include <stdio.h>
#include <stdlib.h>
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "FAIL: %s (%s:%d)\n", #condition, __FILE__, __LINE__); \
        fflush(stderr); \
        exit(EXIT_FAILURE); \
    } \
} while (0)
#endif
