#include "priority_strategy.hpp"
#include <gtest/gtest.h>

namespace {
    const PriorityInput kHigh{ 5.0, 300.0, 120.0 };   // нормовані: 1.0 / 0.5 / 0.25
    const PriorityInput kMid{ 3.0, 60.0, 60.0 };      // нормовані: 0.6 / 0.1 / 0.125
}

TEST(StrategyPattern, MaxNormalized) {
    MaxNormalizedPriority s;
    EXPECT_NEAR(s.calculate(kHigh), 100.0, 1e-9);
    EXPECT_NEAR(s.calculate(kMid), 60.0, 1e-9);
}

TEST(StrategyPattern, WeightedSumUsesRawParameters) {
    WeightedSumPriority s;
    EXPECT_NEAR(s.calculate(kHigh), 39.5, 1e-9);   // 0.5*5 + 0.2*5 + 0.3*120
    EXPECT_NEAR(s.calculate(kMid), 19.7, 1e-9);    // 0.5*3 + 0.2*1 + 0.3*60
}

TEST(StrategyPattern, NormalizedWeightedSum) {
    NormalizedWeightedPriority s;
    EXPECT_NEAR(s.calculate(kHigh), 67.5, 1e-9);   // 100*(0.5*1 + 0.2*0.5 + 0.3*0.25)
    EXPECT_NEAR(s.calculate(kMid), 35.75, 1e-9);
}

TEST(StrategyPattern, ValuesAboveLimitsAreClamped) {
    const PriorityInput extreme{ 10.0, 1200.0, 900.0 };
    EXPECT_NEAR(MaxNormalizedPriority{}.calculate(extreme), 100.0, 1e-9);
    EXPECT_NEAR(NormalizedWeightedPriority{}.calculate(extreme), 100.0, 1e-9);
}

TEST(StrategyPattern, ZeroInputGivesZero) {
    const PriorityInput zero{};
    EXPECT_DOUBLE_EQ(MaxNormalizedPriority{}.calculate(zero), 0.0);
    EXPECT_DOUBLE_EQ(WeightedSumPriority{}.calculate(zero), 0.0);
    EXPECT_DOUBLE_EQ(NormalizedWeightedPriority{}.calculate(zero), 0.0);
}

TEST(StrategyPattern, ZeroLimitDoesNotDivideByZero) {
    PriorityLimits limits;
    limits.maxWaitMinutes = 0;
    EXPECT_NEAR(MaxNormalizedPriority{ limits }.calculate({ 0.0, 0.0, 100.0 }), 0.0, 1e-9);
}

TEST(StrategyPattern, CalculatorSwapsAlgorithmAtRuntime) {
    RegisteredEvent ev;
    ev.severity = 5;
    ev.durationSec = 300;
    ev.eventTime = "2026-11-17 12:00:00";
    const std::string now = "2026-11-17 14:00:00";            // очікування 120 хв

    PriorityCalculator calc(makePriorityStrategy("max"));
    EXPECT_EQ(calc.strategy().name(), "MaxNormalized");
    EXPECT_NEAR(calc.priorityOf(ev, now), 100.0, 1e-9);

    calc.setStrategy(makePriorityStrategy("weighted"));
    EXPECT_EQ(calc.strategy().name(), "WeightedSum");
    EXPECT_NEAR(calc.priorityOf(ev, now), 39.5, 1e-9);

    calc.setStrategy(makePriorityStrategy("normalized"));
    EXPECT_EQ(calc.strategy().name(), "NormalizedWeightedSum");
    EXPECT_NEAR(calc.priorityOf(ev, now), 67.5, 1e-9);
}

TEST(StrategyPattern, FactoryRejectsUnknownNameAndNullStrategy) {
    EXPECT_THROW(makePriorityStrategy("random"), std::invalid_argument);
    EXPECT_THROW(PriorityCalculator(nullptr), std::invalid_argument);
    PriorityCalculator calc(makePriorityStrategy("max"));
    EXPECT_THROW(calc.setStrategy(nullptr), std::invalid_argument);
    EXPECT_EQ(calc.strategy().name(), "MaxNormalized");     // стратегія не втрачена
}

TEST(StrategyPattern, PriorityInputFromEvent) {
    RegisteredEvent ev;
    ev.severity = 4;
    ev.durationSec = 90;
    ev.eventTime = "2026-11-17 12:00:00";

    const PriorityInput in = makePriorityInput(ev, "2026-11-17 14:30:00");
    EXPECT_DOUBLE_EQ(in.importance, 4.0);
    EXPECT_DOUBLE_EQ(in.durationSec, 90.0);
    EXPECT_DOUBLE_EQ(in.waitMinutes, 150.0);

    EXPECT_DOUBLE_EQ(makePriorityInput(ev, "2026-11-17 11:00:00").waitMinutes, 0.0);   // час у минулому
    EXPECT_THROW(makePriorityInput(ev, "not a time"), std::invalid_argument);
}
