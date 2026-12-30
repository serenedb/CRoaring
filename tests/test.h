#pragma once

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#ifdef __cplusplus
#define ROARING_EXTERN extern "C"
#else
#define ROARING_EXTERN extern
#endif

typedef void (*roaring_test_fn)(void**);
typedef int (*roaring_hook_fn)(void**);

ROARING_EXTERN void roaring_register_test(const char* suite, const char* name,
                                          const char* file, int line,
                                          roaring_test_fn test,
                                          roaring_hook_fn setup,
                                          roaring_hook_fn teardown,
                                          void* state);
ROARING_EXTERN void roaring_test_failure(const char* file, int line,
                                         const char* format, ...);

#define ROARING_SUITE(name) \
    ROARING_EXTERN void roaring_register_##name(const char* suite)
#define ROARING_TEST_WITH_TEARDOWN(name, teardown)                      \
    roaring_register_test(suite, #name, __FILE__, __LINE__, name, NULL, \
                          teardown, NULL)
#define ROARING_TEST(name) ROARING_TEST_WITH_TEARDOWN(name, NULL)

#if defined(__cplusplus) || \
    (defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L)
#define DEFINE_TEST(name) static void name(void**)
#else
#define DEFINE_TEST(name) static void name(void** state)
#endif

#define fail_msg(...) roaring_test_failure(__FILE__, __LINE__, __VA_ARGS__)
#define assert_true(expr)                   \
    do {                                    \
        if (!(expr)) fail_msg("%s", #expr); \
    } while (0)
#define assert_false(expr) assert_true(!(expr))
#define assert_non_null(expr) assert_true((expr) != NULL)
#define assert_null(expr) assert_true((expr) == NULL)
#define assert_ptr_equal(a, b) assert_true((a) == (b))
#define assert_ptr_not_equal(a, b) assert_true((a) != (b))
#define assert_int_equal(a, b)                                          \
    do {                                                                \
        const uintmax_t actual_ = (uintmax_t)(a);                       \
        const uintmax_t expected_ = (uintmax_t)(b);                     \
        if (actual_ != expected_)                                       \
            fail_msg("%s != %s (%" PRIuMAX " != %" PRIuMAX ")", #a, #b, \
                     actual_, expected_);                               \
    } while (0)
#define assert_int_not_equal(a, b) assert_true((uintmax_t)(a) != (uintmax_t)(b))
#define assert_uint_in_range(v, lo, hi) assert_true((lo) <= (v) && (v) <= (hi))
#define assert_memory_equal(a, b, len) assert_true(memcmp(a, b, len) == 0)
#define assert_string_equal(a, b) assert_true(strcmp(a, b) == 0)

#define DESCRIBE_TEST fprintf(stderr, "--- %s\n", __func__)

#define assert_bitmap_validate(b)                                            \
    do {                                                                     \
        const char *internal_reason_buf = NULL;                              \
        if (!roaring_bitmap_internal_validate((b), &internal_reason_buf)) {  \
            fail_msg("internal validation failed: %s", internal_reason_buf); \
        }                                                                    \
    } while (0)
