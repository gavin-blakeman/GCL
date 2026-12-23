
#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

// Standard C++ libraries
#include <iomanip>
#include <list>
#include <string>
#include <vector>

#include "../include/stringFunctions.h"


GTEST_TEST(stringFunctions_test, tokenise_toList)
{
  using namespace GCL;
  std::string testStr = "Tokenize.this.string";
  std::list<std::string> reqStr = {"Tokenize", "this", "string"};
  std::list<std::string> opStr;

  ASSERT_NO_THROW(tokeniseString(opStr, testStr););
  EXPECT_EQ(reqStr, opStr);
}

GTEST_TEST(stringFunctions_test, tokenise_toVector)
{
  using namespace GCL;
  std::string testStr = "Tokenize.this.string";
  std::vector<std::string> reqStr = {"Tokenize", "this", "string"};
  std::vector<std::string> opStr;

  ASSERT_NO_THROW(tokeniseString(opStr, testStr));
  EXPECT_EQ(reqStr, opStr);

  testStr = "Tokenize this string";
  opStr.clear();
  ASSERT_NO_THROW(tokeniseString(opStr, testStr, " "));
  EXPECT_EQ(reqStr, opStr);

  testStr = "REL  CNF  GMCO GMPS MACM PRC  SETC";
  opStr.clear();
  ASSERT_NO_THROW(tokeniseString(opStr, testStr, " "));
  EXPECT_EQ(opStr.size(), 10);
  EXPECT_EQ(opStr[0], "REL");
  EXPECT_EQ(opStr[2], "CNF");
}

GTEST_TEST(stringFunctions_test, test_cleanDecimal)
{
  using namespace GCL;
  class cspd : public std::numpunct<char>  // 'Comma separated, point decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\3"; }
    virtual char do_thousands_sep() const override { return ','; }
    virtual char do_decimal_point() const override { return '.'; }
  public:
    cspd() : numpunct() {}
  };

  class pscd : public std::numpunct<char>  // 'point separated, comma decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\3"; }
    virtual char do_thousands_sep() const override { return '.'; }
    virtual char do_decimal_point() const override { return ','; }
  public:
    pscd() : numpunct() {}
  };

  class sscd : public std::numpunct<char>  // 'space separated, comma decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\3"; }
    virtual char do_thousands_sep() const override { return ' '; }
    virtual char do_decimal_point() const override { return ','; }
  public:
    sscd() : numpunct() {}
  };

  class sspd : public std::numpunct<char>  // 'space seperated, point decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\3"; }
    virtual char do_thousands_sep() const override { return ' '; }
    virtual char do_decimal_point() const override { return '.'; }
  public:
    sspd() : numpunct() {}
  };

  class nspd : public std::numpunct<char>  // no seperated, point decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\0"; }
    virtual char do_decimal_point() const override { return '.'; }
  public:
    nspd() : numpunct() {}
  };

  class nscd : public std::numpunct<char>  // no seperated, comma decimal
  {
  protected:
    virtual string_type do_grouping() const override { return "\0"; }
    virtual char do_decimal_point() const override { return ','; }
  public:
    nscd() : numpunct() {}
  };


  std::ostringstream strm;
  strm.precision(10);

  std::string szTest("123,456.00");
  std::string szResult("123456.00");
  cleanDecimal(szTest);
  EXPECT_EQ(szTest, szResult);

  szTest.push_back('-');
  szResult.insert(0, "-");
  cleanDecimal(szTest);
  EXPECT_EQ(szTest, szResult);

  double dTest = 123456.789;
  std::ostringstream strmResult;
  strmResult.precision(10);
  strmResult << "123456.789";
  szResult = strmResult.str();

  strm.imbue(std::locale(strm.getloc(), new cspd));
  strm << dTest;
  szTest = strm.str();
  cleanDecimal(szTest);
  EXPECT_EQ(szTest, szResult);

  // Change locale to ".xxx.xxx,00"

  strm.str("");
  strm.imbue(std::locale(strm.getloc(), new pscd));
  strm << dTest;
  szTest = strm.str();
  cleanDecimal(szTest);
  EXPECT_EQ(szTest, szResult);

  strm.str("");
  strm.imbue(std::locale(strm.getloc(), new sscd));
  strm << dTest;
  szTest = strm.str();
  cleanDecimal(szTest);
  EXPECT_EQ(szTest, szResult);
}



GTEST_TEST(stringFunctions_test, trim_view)
{
  using namespace GCL;

  EXPECT_EQ(trim(std::string_view{"  key = value \t\r\n"}), "key = value");
  EXPECT_EQ(trim(std::string_view{"value"}), "value");
  EXPECT_EQ(trim(std::string_view{" \t\v\f\r\n"}), "");
  EXPECT_EQ(trim(std::string_view{}), "");
  EXPECT_EQ(trim(std::string_view{"a"}), "a");
  EXPECT_EQ(trim(std::string_view{" a b "}), "a b");

  std::string_view const source{"  inner  "};
  std::string_view const t = trim(source);
  EXPECT_EQ(t.data(), source.data() + 2) << "the result refers to the caller's characters";

  static_assert(trim(std::string_view{" x "}) == "x");
}

GTEST_TEST(stringFunctions_test, trim_string_inPlace)
{
  using namespace GCL;

  std::string s{"\t  section  \n"};
  trim(s);
  EXPECT_EQ(s, "section");

  s = "   ";
  trim(s);
  EXPECT_EQ(s, "");

  s = "unchanged";
  trim(s);
  EXPECT_EQ(s, "unchanged");

  std::string const c{"  const  "};
  EXPECT_EQ(trim(c), "const") << "a const string uses the string_view overload";
}

GTEST_TEST(stringFunctions_test, toUpper)
{
  std::string s{"abc-XYZ_09 z"};
  GCL::toUpper(s);
  EXPECT_EQ(s, "ABC-XYZ_09 Z");
}

GTEST_TEST(stringFunctions_test, tokenise_whitespaceOnlyToken)
{
  std::string_view sv{"a,  ,b"};

  EXPECT_EQ(GCL::tokeniseString(sv, ","), "a");
  EXPECT_EQ(GCL::tokeniseString(sv, ","), "");
  EXPECT_EQ(GCL::tokeniseString(sv, ","), "b");
  EXPECT_EQ(GCL::tokeniseString(sv, ","), std::nullopt);
}

GTEST_TEST(stringFunctions_test, extract_token)
{
  std::string_view sv{"key=value=more"};

  EXPECT_EQ(GCL::extract_token(sv, '='), "key");
  EXPECT_EQ(sv, "value=more") << "the delimiter is removed";
  EXPECT_EQ(GCL::extract_token(sv, "=;"), "value");
  EXPECT_EQ(GCL::extract_token(sv, '='), "more");
  EXPECT_TRUE(sv.empty());
  EXPECT_EQ(GCL::extract_token(sv, '='), "");

  std::string_view lead{";x"};
  EXPECT_EQ(GCL::extract_token(lead, ';'), "");
  EXPECT_EQ(lead, "x");
}
