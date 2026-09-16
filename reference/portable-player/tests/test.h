#ifndef GMDJ_TEST_H
#define GMDJ_TEST_H

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition) do {                                                   \
    if (!(condition)) {                                                         \
        fprintf(stderr, "%s:%d: CHECK failed: %s\n",                         \
                __FILE__, __LINE__, #condition);                                \
        return 0;                                                               \
    }                                                                           \
} while (0)

#define RUN(test_function) do {                                                 \
    if (!(test_function())) {                                                   \
        fprintf(stderr, "FAIL: %s\n", #test_function);                       \
        return EXIT_FAILURE;                                                    \
    }                                                                           \
    printf("PASS: %s\n", #test_function);                                    \
} while (0)

#endif

