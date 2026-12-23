#include <gtest/gtest.h>

#include <sstream>
#include <vector>
#include <string>
#include <tuple>

#include "include/parsers/token.h"


std::vector<GCL::parsers::CToken> tokens;

class CLexerTest : public GCL::parsers::CLexer
{
public:
  CLexerTest(std::istream &is) : CLexer(is, tokens) {}
  void nextToken() {}

  bool matchTest(const char c) { return match(c); }
  bool matchTest(std::string const &str) { return match(str); }
};


GTEST_TEST(parser_token_test, constructor_and_destructor)
{
  std::stringstream stream;

  stream << "This is a test.";

  CLexerTest lexer(stream);
}

GTEST_TEST(parser_token_test, test_match)
{
  std::stringstream stream;

  stream << "This is a /test.";

  CLexerTest lexer(stream);

  EXPECT_TRUE(lexer.matchTest('T'));

  EXPECT_TRUE(lexer.matchTest("This"));

}


