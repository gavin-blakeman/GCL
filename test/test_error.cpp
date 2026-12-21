#include <gtest/gtest.h>


#include <list>
#include <string>
#include <vector>

#include "include/error.h"


TEST(error_test, SIGNAL_test)
{
  using namespace GCL;

  ASSERT_THROW(SIGNAL(1), CSignal);

  try
  {
    SIGNAL(2);
  }
  catch(CSignal const&s)
  {
    EXPECT_EQ(s.signal(), 2);
  }
}



