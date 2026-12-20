#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

#include <set>
#include <string>

#include "include/functions.h"


GTEST_TEST(functions_test, test_includeExclude)
{
  using namespace GCL;

  std::set<int> include = { 1, 2, 3};
  std::set<int> exclude = { 3, 4, 5};

  EXPECT_TRUE(includeExclude(include, exclude, 1));    // Include
  EXPECT_TRUE(includeExclude(include, exclude, 3));    // Include 3 in both. Should return true.
  EXPECT_FALSE(includeExclude(include, exclude, 4));   // Exclude
  EXPECT_FALSE(includeExclude(include, exclude, 7));   // Not in either, exclude.

  include.clear();
  EXPECT_TRUE(includeExclude(include, exclude, 1));    // Include, not excluded
  EXPECT_FALSE(includeExclude(include, exclude, 3));    // Exclude, empty include
  EXPECT_FALSE(includeExclude(include, exclude, 4));   // Exlude
  EXPECT_TRUE(includeExclude(include, exclude, 7));   // Include, empty include.
}

