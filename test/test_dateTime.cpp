#include <gtest/gtest.h>


#include <vector>
#include <string>
#include <tuple>

#include <fmt/format.h>
#include <fmt/chrono.h>

#include "include/dateTime.h"

// (Boost.Test print suppression for GCL::date_t::valueType removed)

namespace GCL
{
  std::ostream &boost_test_print_type(std::ostream &ostr, GCL::date_t::valueType dv)
  {
    ostr << fmt::format("{:%Y-%m-%d}", dv);
    return ostr;
  }
}


TEST(dateTime_test, comparison_test)
{
  using namespace GCL;

  date_t date1("2020-04-01");
  date_t date2("2020-04-02");
  date_t date3("2020-04-01");

  EXPECT_EQ(date1, date3);
  EXPECT_NE(date1, date2);
  EXPECT_TRUE(date1 < date2);
  EXPECT_TRUE(date2 > date1);
  EXPECT_TRUE(date1 <= date2);
  EXPECT_TRUE(date2 >= date1);
  EXPECT_TRUE(date1 >= date3);
  EXPECT_TRUE(date1 <= date3);
}

TEST(dateTime_test, isDate_test)
{
  using namespace GCL;

//  for (auto &testDate: dates)
//  {
//    ASSERT_NO_THROW(isDate(std::get<0>(testDate)));
//
//    if (std::get<1>(testDate))
//    {
//      EXPECT_TRUE(isDate(std::get<0>(testDate)));
//    }
//    else
//    {
//      EXPECT_FALSE(isDate(std::get<0>(testDate)));
//    }
//  }
}

TEST(dateTime_test, parseDate_test_withformat)
{
  using namespace GCL;

  std::vector<std::pair<std::string, std::string>> testDates =
  {
     { "2020-05-30", "%Y-%m-%d" },
     { "2020/05/30", "%Y/%m/%d" },
     { "30/05/2020", "%d/%m/%Y" },
     { "30/5/2020", "%d/%m/%Y" },
     { "30/5/20", "%d/%m/%y" },
     { "30.05.2020", "%d.%m.%Y" },
  };
  date_t dateValue(std::chrono::sys_days(std::chrono::May/30/2020));

  for (auto &testDate: testDates)
  {
    ASSERT_NO_THROW(parseDate(testDate.first, testDate.second));
    EXPECT_EQ(dateValue, parseDate(testDate.first, testDate.second));
  }
}

TEST(dateTime_test, parseDate_test)
{
  using namespace GCL;

  std::vector<std::string> testDates =
  {
     "2020-05-30",
     "2020/05/30",
     "30/05/2020",
     "30/5/2020",
     "30/5/20",
     "30.05.2020",
  };
  date_t dateValue(std::chrono::sys_days(std::chrono::May/30/2020));

  for (auto &testDate: testDates)
  {
    ASSERT_NO_THROW(parseDate(testDate));
    EXPECT_EQ(dateValue, parseDate(testDate));
  }

  testDates.clear();
  testDates =
  {
     "2020-5-09",
     "2020/5/9",
     "09/5/2020",
     "09/5/2020",
     "9/5/20",
     "09.05.2020",
  };
  dateValue = std::chrono::sys_days(std::chrono::May/9/2020);

  for (auto &testDate: testDates)
  {
    ASSERT_NO_THROW(parseDate(testDate));
    EXPECT_EQ(dateValue, parseDate(testDate));
  }

}

TEST(dateTime_test, date_t_defaultConstructor)
{

  ASSERT_NO_THROW(GCL::date_t date);
}

//TEST(dateTime_test, date_t_stringConstructor)
//{
//  using namespace GCL;
//  using namespace std::chrono;
//
//  std::chrono::time_point<std::chrono::system_clock> testResult(2020/May/30);
//
//  for (auto &testDate: dates)
//  {
//    if (testDate.second)
//    {
//      ASSERT_NO_THROW(date_t::date_t(testDate.first));
//
//      date_t test(testDate.first);
//
//      EXPECT_EQ(test, testResult);
//    }
//    else
//    {
//      ASSERT_THROW(date_t::date_t(testDate.first), std::runtime_error);
//    }
//  }
//}

//TEST(dateTime_test, date_t_month)
//{
//  using namespace GCL;
//
//  for (auto &testDate: dates)
//  {
//    if (testDate.second)
//    {
//      ASSERT_NO_THROW(date_t::date_t(testDate.first));
//
//      date_t test(testDate.first);
//
//      EXPECT_EQ(test.month, month_t("May"));
//    }
//    else
//    {
//      ASSERT_THROW(date_t::date_t(testDate.first), std::runtime_error);
//    }
//  }
//}

//TEST(dateTime_test, date_t_year)
//{
//  using namespace GCL;
//
//  for (auto &testDate: dates)
//  {
//    if (testDate.second)
//    {
//      ASSERT_NO_THROW(date_t::date_t(testDate.first));
//
//      date_t test(testDate.first);
//
//      EXPECT_EQ(test.year(), year_t(2020));
//    }
//    else
//    {
//      ASSERT_THROW(date_t::date_t(testDate.first), std::runtime_error);
//    }
//  }
//}


