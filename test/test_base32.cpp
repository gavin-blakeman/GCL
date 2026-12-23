#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

#include <cstdint>
#include <string>
#include <string_view>

#include "include/base32.h"


GTEST_TEST(base32_test, test_B32_to_value_char)
{
	using namespace GCL;

	EXPECT_EQ(B32_to_value('M'), 12);
}

GTEST_TEST(base32_test, test_value_to_B32_uint8)
{
	using namespace GCL;

	EXPECT_EQ(value_to_B32(static_cast<std::uint8_t>(12)), 'M');
}


GTEST_TEST(base32_test, test_B32_to_value_string)
{
  using namespace GCL;

  std::string testString("MZXW6TYB");

  EXPECT_EQ(B32_to_value(testString), 439956229889);
}

GTEST_TEST(base32_test, test_value_to_B32_uint64)
{
	using namespace GCL;
	union test_t
	{
		char testChar[8];
		std::uint64_t U64;
	};

	test_t testData {.U64 = 0};
	testData.U64 += 'f';
	testData.U64 <<= 8;
	testData.U64 += 'o';
	testData.U64 <<= 8;
	testData.U64 += 'o';
	testData.U64 <<= 8;
	testData.U64 += 'b';
	testData.U64 <<= 8;
	testData.U64 += 'a';

	std::string rv  = value_to_B32(testData.U64);

	EXPECT_EQ(rv, std::string("MZXW6YTB"));

}

