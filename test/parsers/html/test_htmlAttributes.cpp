#include <gtest/gtest.h>

// Standard C++ libraries.
#include <filesystem>
#include <fstream>
#include <list>
#include <sstream>
#include <vector>
#include <string>
#include <tuple>

#include "include/parsers/html/htmlAttributes.h"


GTEST_TEST(parser_html_attributes, constructor_and_destructor)
{
  using namespace GCL::parsers::html;

  CHTMLAttribute test1("class", "Value");
  EXPECT_EQ(test1.attribute(), "class");
  EXPECT_EQ(test1.value(), "Value");

  CHTMLAttribute test2(ATTR_CLASS, "Value");
  EXPECT_EQ(test2.attribute(), "class");
  EXPECT_EQ(test2.value(), "Value");

  std::string szTest("Value");
  CHTMLAttribute test3(ATTR_CLASS, std::move(szTest));

  EXPECT_TRUE(szTest.empty());
  EXPECT_EQ(test3.attribute(), "class");
  EXPECT_EQ(test3.value(), "Value");
}

GTEST_TEST(parser_html_attributes, test_equality)
{
  using namespace GCL::parsers::html;

  CHTMLAttribute test1("class", "Value");
  CHTMLAttribute test2(ATTR_CLASS, "Value");

  EXPECT_EQ(test1, test2);

  EXPECT_EQ(test1, "class");

  EXPECT_EQ(test2, ATTR_CLASS);
}

GTEST_TEST(parser_html_attributes, test_attributes)
{
  using namespace GCL::parsers::html;

  CHTMLAttribute test(ATTR_CLASS, "Value");
  EXPECT_EQ(test, ATTR_CLASS);
  EXPECT_EQ(test.attribute(), "class");
}

