#include "priority_strategy.hpp"
#include "time_utils.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
    double normalize(double value, double maxValue) {
        if (maxValue <= 0.0) return 0.0;
        return std::clamp(value / maxValue, 0.0, 1.0);
    }
}

double MaxNormalizedPriority::calculate(const PriorityInput& in) const {
    const double a = normalize(in.importance, limits_.maxImportance);
    const double b = normalize(in.durationSec, limits_.maxDurationSec);
    const double c = normalize(in.waitMinutes, limits_.maxWaitMinutes);
    return 100.0 * std::max({ a, b, c });
}

double WeightedSumPriority::calculate(const PriorityInput& in) const {
    // сирі значення: важливість (бали), тривалість (хв), очікування (хв)
    return weights_.importance * in.importance
         + weights_.duration * (in.durationSec / 60.0)
         + weights_.wait * in.waitMinutes;
}

double NormalizedWeightedPriority::calculate(const PriorityInput& in) const {
    const double a = normalize(in.importance, limits_.maxImportance);
    const double b = normalize(in.durationSec, limits_.maxDurationSec);
    const double c = normalize(in.waitMinutes, limits_.maxWaitMinutes);
    return 100.0 * (weights_.importance * a + weights_.duration * b + weights_.wait * c);
}

std::unique_ptr<PriorityStrategy> makePriorityStrategy(const std::string& kind) {
    if (kind == "max")        return std::make_unique<MaxNormalizedPriority>();
    if (kind == "weighted")   return std::make_unique<WeightedSumPriority>();
    if (kind == "normalized") return std::make_unique<NormalizedWeightedPriority>();
    throw std::invalid_argument("Unknown priority strategy: '" + kind + "'");
}

PriorityInput makePriorityInput(const RegisteredEvent& event, const std::string& referenceTime) {
    const auto wait = minutesBetween(event.eventTime, referenceTime);
    if (!wait) throw std::invalid_argument("Invalid timestamp format (expected YYYY-MM-DD HH:MM:SS)");
    PriorityInput in;
    in.importance = event.severity;
    in.durationSec = event.durationSec;
    in.waitMinutes = std::max(0.0, *wait);
    return in;
}

PriorityCalculator::PriorityCalculator(std::unique_ptr<PriorityStrategy> strategy)
    : strategy_(std::move(strategy)) {
    if (!strategy_) throw std::invalid_argument("Strategy must not be null");
}

void PriorityCalculator::setStrategy(std::unique_ptr<PriorityStrategy> strategy) {
    if (!strategy) throw std::invalid_argument("Strategy must not be null");
    strategy_ = std::move(strategy);
}

double PriorityCalculator::priorityOf(const RegisteredEvent& event,
                                      const std::string& referenceTime) const {
    return strategy_->calculate(makePriorityInput(event, referenceTime));
}
