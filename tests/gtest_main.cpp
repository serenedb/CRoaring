#include <gtest/gtest.h>

#include "gtest.hpp"

int main(int argc, char** argv) {
    RegisterRoaringTests();
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
