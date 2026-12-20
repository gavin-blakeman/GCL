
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


