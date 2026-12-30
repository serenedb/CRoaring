#include <stdint.h>

#include <roaring/portability.h>

#include "test.h"

DEFINE_TEST(test_non_atomic_refcount) {
    croaring_refcount_t refcount = 2;

    assert_false(croaring_refcount_is_unique(&refcount));
    assert_false(croaring_refcount_dec(&refcount));
    assert_int_equal(croaring_refcount_get(&refcount), 1);
    assert_true(croaring_refcount_is_unique(&refcount));
    assert_true(croaring_refcount_dec(&refcount));
    assert_int_equal(croaring_refcount_get(&refcount), 0);
    assert_false(croaring_refcount_is_unique(&refcount));
}

ROARING_SUITE(refcount_unit) { ROARING_TEST(test_non_atomic_refcount); }
