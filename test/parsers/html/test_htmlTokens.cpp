#include <gtest/gtest.h>


#include <filesystem>
#include <sstream>
#include <string>

#include "include/parsers/html/htmlTokens.h"


TEST(htmlTokens_test, constructor_and_destructor)
{
  using namespace GCL::parsers::html;

  CHTMLToken token;
  EXPECT_EQ(token.type(), CHTMLToken::TT_NONE);

  CHTMLToken t2(CHTMLToken::TT_CHARACTER);
  EXPECT_EQ(t2.type(), CHTMLToken::TT_CHARACTER);
}

TEST(htmlTokens_test, test_DOCTYPE)
{
  using namespace GCL::parsers::html;

  CHTMLToken token;
  ASSERT_NO_THROW(token.type(CHTMLToken::TT_DOCTYPE));
  EXPECT_EQ(token.type(), CHTMLToken::TT_DOCTYPE);
  EXPECT_FALSE(token.forceQuirks());
  EXPECT_FALSE(token.hasSystemIdentifier());
  EXPECT_FALSE(token.hasPublicIdentifier());

  token.forceQuirks(true);
  EXPECT_TRUE(token.forceQuirks());

  token.setPublicIdentifierEmpty();
  EXPECT_TRUE(token.hasPublicIdentifier());

  token.setSystemIdentifierEmpty();
  EXPECT_TRUE(token.hasSystemIdentifier());
}

TEST(htmlTokens_test, test_TAG)
{
  using namespace GCL::parsers::html;

  CHTMLToken token;
  ASSERT_NO_THROW(token.type(CHTMLToken::TT_TAG_START));
  EXPECT_EQ(token.type(), CHTMLToken::TT_TAG_START);
  EXPECT_FALSE(token.isSelfClosing());

  token.selfClosing(true);
  EXPECT_TRUE(token.isSelfClosing());
}

