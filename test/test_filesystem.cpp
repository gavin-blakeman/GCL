#include <gtest/gtest.h>

#include <list>
#include <string>
#include <vector>

#include <fmt/format.h>
#include <fmt/chrono.h>

#include <GCL>

#include "include/filesystem.h"


GTEST_TEST(filesystem_test, get_tempFileName)
{
  using namespace GCL;

  std::filesystem::path tfn;

  ASSERT_NO_THROW(tfn = temporaryFilename(10));

  // The file should have no extension.

  EXPECT_TRUE(tfn.extension().empty());
  EXPECT_FALSE(tfn.filename().empty());
  EXPECT_FALSE(tfn.parent_path().empty());

  // Check length

  std::string temp = tfn.filename().string();
  EXPECT_EQ(temp.size(), 10);

  // Check uniqueness and a directory exists.

  EXPECT_TRUE(std::filesystem::exists(tfn.parent_path()));
  EXPECT_FALSE(std::filesystem::exists(tfn));
}

GTEST_TEST(filesystem_test, expandFileName_string)
{
  std::string szTest = "Test-{%Y-%m}";
  GCL::date_t date;
  std::string szExpected = fmt::format("Test-{:%Y-%m}", date.date());

  std::string szResult = GCL::expandFileName(szTest).native();

  EXPECT_EQ(szResult, szExpected);

  szTest = "Test-{:%Y-%m}";
  szExpected = fmt::format("Test-{:%Y-%m}", date.date());

  szResult = GCL::expandFileName(szTest).native();

  EXPECT_EQ(szResult, szExpected);
}

