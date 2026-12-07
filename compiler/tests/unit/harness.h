#ifndef SC_TEST_HARNESS_H
#define SC_TEST_HARNESS_H

#include <stdio.h>
#include <string.h>

static int sc_fails;

#define CHECK(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
        sc_fails++; \
    } \
} while (0)

#define CHECK_EQ_STR(a, b) do { \
    if (strcmp((a), (b)) != 0) { \
        fprintf(stderr, "%s:%d: CHECK failed: %s == %s\n", __FILE__, __LINE__, #a, #b); \
        sc_fails++; \
    } \
} while (0)

#define TEST_MAIN_END() return sc_fails ? 1 : 0;

#endif
