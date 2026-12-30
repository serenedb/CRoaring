if(NOT TARGET gtest AND ROARING_USE_CPM)
  CPMAddPackage(
    NAME googletest
    GITHUB_REPOSITORY google/googletest
    GIT_TAG v1.18.0
    OPTIONS "BUILD_GMOCK OFF" "INSTALL_GTEST OFF"
  )
endif()
if(NOT TARGET gtest)
  find_package(GTest REQUIRED)
  set(ROARING_GTEST GTest::gtest)
else()
  set(ROARING_GTEST gtest)
endif()

set(ROARING_TEST_FILES
  add_offset.c
  array_container_unit.c
  art_unit.cpp
  bitset_container_unit.c
  c_example1.c
  c_readme_example.c
  cbitset_unit.c
  container_comparison_unit.c
  cpp_example1.cpp
  cpp_example2.cpp
  cpp_random_unit.cpp
  cpp_readme_example.cpp
  cpp_roaring64_unit.cpp
  cpp_unit.cpp
  format_portability_unit.c
  mixed_container_unit.c
  refcount_unit.c
  roaring64_serialization.cpp
  roaring64_unit.cpp
  robust_deserialization_unit.c
  run_container_unit.c
  toplevel_unit.c
  util_unit.c
)
if(NOT WIN32)
  list(APPEND ROARING_TEST_FILES realdata_unit.c)
endif()
find_package(Threads)
if(Threads_FOUND)
  list(APPEND ROARING_TEST_FILES threads_unit.cpp)
endif()

set(suites "")
foreach(source IN LISTS ROARING_TEST_FILES)
  get_filename_component(name "${source}" NAME_WE)
  string(APPEND suites "ROARING_SUITE(${name});\n")
  if(ROARING_BUILD_C_TESTS_AS_CPP AND source MATCHES "\\.c$")
    set_source_files_properties(${source} PROPERTIES LANGUAGE CXX)
  endif()
endforeach()
file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/suites.inc" CONTENT "${suites}")

add_library(croaring-test-objects OBJECT gtest.cpp ${ROARING_TEST_FILES})
target_link_libraries(croaring-test-objects PUBLIC roaring ${ROARING_GTEST})
target_include_directories(croaring-test-objects PRIVATE "${CMAKE_CURRENT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}/cpp")
target_compile_definitions(croaring-test-objects PRIVATE ROARING_EXCEPTIONS=$<BOOL:${ROARING_EXCEPTIONS}>)
if(ROARING_UNSAFE_FROZEN_TESTS)
  target_compile_definitions(croaring-test-objects PRIVATE ROARING_UNSAFE_FROZEN_TESTS=1)
endif()
set_source_files_properties(refcount_unit.c PROPERTIES COMPILE_DEFINITIONS
  CROARING_ATOMIC_IMPL=CROARING_ATOMIC_IMPL_NONE)
if(Threads_FOUND)
  target_link_libraries(croaring-test-objects PUBLIC Threads::Threads)
endif()
if(NOT MSVC)
  target_compile_options(croaring-test-objects PRIVATE -fexceptions -UNDEBUG)
endif()

if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  add_executable(roaring_tests gtest_main.cpp)
  target_link_libraries(roaring_tests PRIVATE croaring-test-objects)
  add_test(NAME roaring_tests COMMAND roaring_tests WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")
endif()

get_directory_property(parent_dir PARENT_DIRECTORY)
configure_file("${parent_dir}/tools/cmake/CTestCustom.cmake" "${CMAKE_BINARY_DIR}")


# The amalgamate_demo and amalgamate_demo_cpp do not catch errors from our
# quick start instructions.

if(BASH_EXECUTABLE AND CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
  set(AMALGAMATION_DIR "${CMAKE_BINARY_DIR}/tests/amalgamation")
  file(MAKE_DIRECTORY "${AMALGAMATION_DIR}")

  add_custom_command(
    OUTPUT "${AMALGAMATION_DIR}/roaring.c" "${AMALGAMATION_DIR}/roaring.h" "${AMALGAMATION_DIR}/roaring.hh"
    COMMAND "${BASH_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/amalgamation.sh" "${AMALGAMATION_DIR}"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Running amalgamation.sh to generate amalgamated files"
    VERBATIM
  )

  add_custom_target(amalgamation ALL
    DEPENDS "${AMALGAMATION_DIR}/roaring.c" "${AMALGAMATION_DIR}/roaring.h" "${AMALGAMATION_DIR}/roaring.hh"
  )

  set(AMALG_C "${AMALGAMATION_DIR}/demo_amalg_c.c")
  file(WRITE "${AMALG_C}" "
#include <stdio.h>
#include <stdlib.h>
#include \"roaring.c\"
int main() {
    roaring_bitmap_t *r1 = roaring_bitmap_create();
    for (uint32_t i = 100; i < 1000; i++) roaring_bitmap_add(r1, i);
    printf(\"cardinality = %d\\n\", (int) roaring_bitmap_get_cardinality(r1));
    roaring_bitmap_free(r1);

    bitset_t *b = bitset_create();
    for (int k = 0; k < 1000; ++k) {
            bitset_set(b, 3 * k);
    }
    printf(\"%zu \\n\", bitset_count(b));
    bitset_free(b);
    return EXIT_SUCCESS;
}
")

  add_executable(amalg_c_demo "${AMALG_C}")
  add_dependencies(amalg_c_demo amalgamation)
  target_include_directories(amalg_c_demo PRIVATE "${AMALGAMATION_DIR}")

  set(AMALG_CPP "${AMALGAMATION_DIR}/demo_amalg_cpp.cpp")
  file(WRITE "${AMALG_CPP}" "
#include <iostream>
#include \"roaring.hh\" // the amalgamated roaring.hh includes roaring64map.hh
#include \"roaring.c\"
int main() {
    roaring::Roaring r1;
    for (uint32_t i = 100; i < 1000; i++) {
        r1.add(i);
    }
    std::cout << \"cardinality = \" << r1.cardinality() << std::endl;

    roaring::Roaring64Map r2;
    for (uint64_t i = 18000000000000000100ull; i < 18000000000000001000ull; i++) {
        r2.add(i);
    }
    std::cout << \"cardinality = \" << r2.cardinality() << std::endl;
    return 0;
}
")

  add_executable(amalg_cpp_demo "${AMALG_CPP}")
  add_dependencies(amalg_cpp_demo amalgamation)
  target_include_directories(amalg_cpp_demo PRIVATE "${AMALGAMATION_DIR}")

  add_test(NAME amalg_c_demo_test COMMAND amalg_c_demo)
  add_test(NAME amalg_cpp_demo_test COMMAND amalg_cpp_demo)
else()
  message(STATUS "Bash executable not found, skipping amalgamation tests.")
endif()
