#include <gtest/gtest.h>

// Standard C++ libraries
#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

// Miscellaneous libraries
#include "include/any.hpp"

namespace
{
  template<typename T>
  concept streamable = requires(std::ostream &os, T const &t) { os << t; };

  struct noString {};                       // no to_string(): cannot be stored

  struct ownString { int v; };              // a to_string() found by ADL: can be stored
  std::string to_string(ownString const &s) { return "own" + std::to_string(s.v); }
}

namespace other
{
  struct X {};
  [[maybe_unused]] std::ostream &operator<<(std::ostream &os, X) { return os; }  // hides GCL's operator<< here

  std::string print(GCL::any const &a)
  {
    std::ostringstream os;
    os << a;                                // found by ADL all the same
    return os.str();
  }
}

  // What any accepts.
static_assert(std::is_constructible_v<GCL::any, int>);
static_assert(std::is_constructible_v<GCL::any, double>);
static_assert(std::is_constructible_v<GCL::any, std::string>);
static_assert(std::is_constructible_v<GCL::any, char const *>);
static_assert(std::is_constructible_v<GCL::any, std::filesystem::path>);
static_assert(std::is_constructible_v<GCL::any, ownString>);
static_assert(!std::is_constructible_v<GCL::any, noString>);
static_assert(!std::is_constructible_v<GCL::any, std::vector<int>>);
static_assert(!std::is_assignable_v<GCL::any &, std::vector<int>>);

  // operator<< no longer captures types that have none of their own.
static_assert(streamable<GCL::any>);
static_assert(!streamable<std::vector<int>::iterator>);
static_assert(!streamable<noString>);
static_assert(!streamable<ownString>);

TEST(any, streamsItsValue)
{
  std::ostringstream os;
  GCL::any const a = 42;
  GCL::any const s = std::string("text");
  GCL::any const o = ownString{7};

  os << a << ' ' << s << ' ' << o;
  EXPECT_EQ(os.str(), "42 text own7");
}

TEST(any, streamsFromInsideStdAndOtherNamespaces)
{
  std::vector<GCL::any> const v{1, 2, 3};
  std::ostringstream os;

  std::copy(v.begin(), v.end(), std::ostream_iterator<GCL::any>(os, ","));   // the call is made inside std
  EXPECT_EQ(os.str(), "1,2,3,");
  EXPECT_EQ(other::print(GCL::any(5)), "5");
}

TEST(any, iteratorsCanBePrintedByGoogleTest)
{
  std::vector<int> const v{1, 2};

  EXPECT_NE(v.begin(), v.end());            // failed to compile when any accepted every type
}

TEST(any, charPointerIsStreamedAsText)
{
  char const *text = "pointer";
  GCL::any const a = text;
  std::ostringstream os;

  os << a;
  EXPECT_EQ(os.str(), "pointer");
}

TEST(any, castToTheContainedType)
{
  GCL::any a = 42;
  GCL::any const c = std::string("text");

  EXPECT_EQ(GCL::any_cast<int>(a), 42);
  EXPECT_EQ(GCL::any_cast<std::string const &>(c), "text");
  EXPECT_EQ(GCL::any_cast<std::string>(GCL::any(std::string("moved"))), "moved");

  GCL::any_cast<int &>(a) = 7;                 // a reference to the contained object
  EXPECT_EQ(GCL::any_cast<int>(a), 7);

  ASSERT_NE(GCL::any_cast<int>(&a), nullptr);
  EXPECT_EQ(*GCL::any_cast<int>(&a), 7);
  EXPECT_EQ(GCL::any_cast<std::string>(&c)->size(), 4u);
}

TEST(any, castToAnotherTypeFails)
{
  GCL::any const a = 42;
  GCL::any const empty;
  GCL::any const *none = nullptr;

  EXPECT_EQ(GCL::any_cast<double>(&a), nullptr);
  EXPECT_EQ(GCL::any_cast<int>(&empty), nullptr);
  EXPECT_EQ(GCL::any_cast<int>(none), nullptr);
  EXPECT_THROW((void) GCL::any_cast<double>(a), std::bad_any_cast);
  EXPECT_THROW((void) GCL::any_cast<int>(empty), std::bad_any_cast);
}
