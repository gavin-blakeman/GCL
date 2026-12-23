#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

#include "include/utf/codePoint.hpp"


GTEST_TEST(parser_codePoint_test, constructors_and_destructor)
{
  using namespace GCL::parsers;

  ASSERT_NO_THROW([[maybe_unused]] codePoint_t cp);
  ASSERT_NO_THROW(codePoint_t cp1('A'));
}

GTEST_TEST(parser_codePoint_test, test_is_equal)
{
  using namespace GCL::parsers;

  codePoint_t cp('a');
  EXPECT_EQ(cp, 'a');

}

GTEST_TEST(parser_codePoint_test, test_isalpha)
{
  using namespace GCL::parsers;

  EXPECT_TRUE(codePoint_t('a').isalpha());
  EXPECT_TRUE(codePoint_t('M').isalpha());
  EXPECT_FALSE(codePoint_t('4').isalpha());
  EXPECT_FALSE(codePoint_t('!').isalpha());
  EXPECT_FALSE(codePoint_t(':').isalpha());
}

GTEST_TEST(parser_codePoint_test, test_islower)
{
  using namespace GCL::parsers;

  EXPECT_TRUE(codePoint_t('a').islower());
  EXPECT_FALSE(codePoint_t('M').islower());
  EXPECT_FALSE(codePoint_t('Z').islower());
  EXPECT_TRUE(codePoint_t('x').islower());
  EXPECT_FALSE(codePoint_t('T').islower());
}

GTEST_TEST(parser_codePoint_test, test_isupper)
{
  using namespace GCL::parsers;

  EXPECT_FALSE(codePoint_t('a').isupper());
  EXPECT_TRUE(codePoint_t('M').isupper());
  EXPECT_TRUE(codePoint_t('Z').isupper());
  EXPECT_FALSE(codePoint_t('x').isupper());
  EXPECT_TRUE(codePoint_t('T').isupper());
}

GTEST_TEST(parser_codePoint_test, test_tolower)
{
  using namespace GCL::parsers;

  EXPECT_EQ(codePoint_t('a').tolower(), 'a');
  EXPECT_EQ(codePoint_t('M').tolower(), 'm');
  EXPECT_EQ(codePoint_t('Z').tolower(), 'z');
  EXPECT_EQ(codePoint_t('x').tolower(), 'x');
  EXPECT_EQ(codePoint_t('T').tolower(), 't');
}

GTEST_TEST(parser_codePoint_test, test_isalphanumeric)
{
  using namespace GCL::parsers;

  EXPECT_TRUE(codePoint_t('a').isalphanumeric());
  EXPECT_TRUE(codePoint_t('z').isalphanumeric());
  EXPECT_TRUE(codePoint_t('A').isalphanumeric());
  EXPECT_TRUE(codePoint_t('Z').isalphanumeric());
  EXPECT_TRUE(codePoint_t('0').isalphanumeric());
  EXPECT_TRUE(codePoint_t('9').isalphanumeric());
  EXPECT_FALSE(codePoint_t('[').isalphanumeric());
  EXPECT_FALSE(codePoint_t('!').isalphanumeric());
}

GTEST_TEST(parser_codePoint_test, test_isHexDigit)
{
  using namespace GCL::parsers;

  EXPECT_TRUE(codePoint_t('a').isHexDigit());
  EXPECT_TRUE(codePoint_t('f').isHexDigit());
  EXPECT_TRUE(codePoint_t('A').isHexDigit());
  EXPECT_TRUE(codePoint_t('F').isHexDigit());
  EXPECT_FALSE(codePoint_t('g').isHexDigit());
  EXPECT_FALSE(codePoint_t('g').isHexDigit());
  EXPECT_TRUE(codePoint_t('0').isHexDigit());
  EXPECT_TRUE(codePoint_t('9').isHexDigit());
  EXPECT_FALSE(codePoint_t('X').isHexDigit());
  EXPECT_FALSE(codePoint_t('x').isHexDigit());
  EXPECT_FALSE(codePoint_t('o').isHexDigit());
  EXPECT_FALSE(codePoint_t('O').isHexDigit());
}

