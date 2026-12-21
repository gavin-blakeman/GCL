#include <gtest/gtest.h>


#include "include/utf/utfString.hpp"


TEST(functions_test, test_constructor_stdString)
{
  using namespace GCL;

  utf_string<char8_t> utf8("Test", UTF8);

//  EXPECT_TRUE(includeExclude(include, exclude, 1));    // Include
//  EXPECT_TRUE(includeExclude(include, exclude, 3));    // Include 3 in both. Should return true.
//  EXPECT_FALSE(includeExclude(include, exclude, 4));   // Exclude
//  EXPECT_FALSE(includeExclude(include, exclude, 7));   // Not in either, exclude.
//
//  include.clear();
//  EXPECT_TRUE(includeExclude(include, exclude, 1));    // Include, not excluded
//  EXPECT_FALSE(includeExclude(include, exclude, 3));    // Exclude, empty include
//  EXPECT_FALSE(includeExclude(include, exclude, 4));   // Exlude
//  EXPECT_TRUE(includeExclude(include, exclude, 7));   // Include, empty include.
}

TEST(functions_test, test_operator_typeCast)
{
  using namespace GCL;

  utf_string<char8_t> utf8;

  auto r = static_cast<std::u16string>(utf8);
}

