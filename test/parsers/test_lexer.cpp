#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

#include <sstream>
#include <vector>
#include <string>
#include <tuple>

#include "include/parsers/lexer.hpp"
#include "include/parsers/token.h"


std::vector<GCL::parsers::CToken> tokens;

static std::vector<std::pair<GCL::parsers::CLexer<std::vector>::tokenID_t, std::string>> const tokenTypes = {};

class CLexerTest : public GCL::parsers::CLexer<std::vector>
{
public:
  CLexerTest(std::istream &is) : CLexer(is, tokenTypes.begin(), tokenTypes.end(), tokens) {}
  void nextToken() {}

  bool matchTest(const char c) { return match(c); }
  bool matchTest(std::string const &str) { return match(str); }
};


GTEST_TEST(parser_lexer_test, constructor_and_destructor)
{
  std::stringstream stream;

  stream << "This is a test.";

  CLexerTest lexer(stream);
}

GTEST_TEST(parser_lexer_test, test_match)
{
  std::stringstream stream;

  stream << "This is a /test.";

  CLexerTest lexer(stream);

  EXPECT_TRUE(lexer.matchTest('T'));

  EXPECT_TRUE(lexer.matchTest("This"));

}


