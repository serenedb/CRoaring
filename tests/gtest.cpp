#include "gtest.hpp"

#include <cstdarg>
#include <cstdio>
#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>

#include "test.h"

extern "C" {
#include "suites.inc"
}

void RegisterRoaringTests() {
#undef ROARING_SUITE
#define ROARING_SUITE(name) roaring_register_##name("Croaring_" #name)
#include "suites.inc"
#undef ROARING_SUITE
}

namespace {

class RoaringTest : public testing::Test {
   public:
    RoaringTest(roaring_test_fn test, roaring_hook_fn setup,
                roaring_hook_fn teardown, void* state)
        : test_(test), setup_(setup), teardown_(teardown), state_(state) {}

   private:
    void SetUp() override {
        if (setup_) {
            ASSERT_EQ(0, setup_(&state_));
        }
    }

    void TestBody() override { test_(&state_); }

    void TearDown() override {
        if (teardown_) {
            ASSERT_EQ(0, teardown_(&state_));
        }
    }

    roaring_test_fn test_;
    roaring_hook_fn setup_;
    roaring_hook_fn teardown_;
    void* state_;
};

TEST(CroaringAssertions, FailureStopsTheTestAndReportsItsOperands) {
    EXPECT_NONFATAL_FAILURE(
        EXPECT_THROW(assert_int_equal(17, 23), testing::AssertionException),
        "17 != 23 (17 != 23)");
    EXPECT_NONFATAL_FAILURE(
        EXPECT_THROW(assert_true(17 > 23), testing::AssertionException),
        "17 > 23");
}

}  // namespace

void roaring_register_test(const char* suite, const char* name,
                           const char* file, int line, roaring_test_fn test,
                           roaring_hook_fn setup, roaring_hook_fn teardown,
                           void* state) {
    testing::RegisterTest(suite, name, nullptr, nullptr, file, line, [=] {
        return new RoaringTest(test, setup, teardown, state);
    });
}

void roaring_test_failure(const char* file, int line, const char* format, ...) {
    char message[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    ADD_FAILURE_AT(file, line) << message;
    throw testing::AssertionException(testing::TestPartResult(
        testing::TestPartResult::kFatalFailure, file, line, message));
}
