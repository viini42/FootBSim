#include "fbs/core/assert.hpp"

#include <gtest/gtest.h>

namespace
{
  TEST(AssertTest, PassingAssertionDoesNothing)
  {
    const int value{ 1 };

    FBS_ASSERT(value == 1, "value is {}", value);

    SUCCEED();
  }

#ifdef FBS_DEBUG
  TEST(AssertDeathTest, FailingAssertionAbortsWithConditionAndMessage)
  {
    const int value{ 2 };

    EXPECT_DEATH(FBS_ASSERT(value == 1, "value is {}", value),
                 "assertion 'value == 1' failed.*value is 2");
  }
#else
  TEST(AssertTest, ConditionIsNotEvaluatedInRelease)
  {
    int evaluations{ 0 };
    auto count_evaluation = [&evaluations]()
    {
      ++evaluations;
      return false;
    };

    // Deliberate side effect: proves the condition is compiled out.
    FBS_ASSERT(count_evaluation(), "never evaluated");

    EXPECT_EQ(evaluations, 0);
  }
#endif
} // namespace
