#pragma once
// =========================== Патерн STRATEGY ===========================
// Показник : пріоритет події відеоспостереження (шкала 0..100 для нормованих алгоритмів)
// Вхідні параметри: важливість, тривалість, час очікування на опрацювання.
// Алгоритми (взаємозамінні):
//   1) MaxNormalizedPriority      - максимум нормованих параметрів
//   2) WeightedSumPriority        - зважена сума "сирих" параметрів
//   3) NormalizedWeightedPriority - нормована зважена сума
#include "models.hpp"
#include <memory>
#include <string>

struct PriorityInput {
    double importance = 0;     // важливість (1..5)
    double durationSec = 0;    // тривалість події, с
    double waitMinutes = 0;    // час очікування на опрацювання, хв
};

struct PriorityWeights {       // сума ваг = 1
    double importance = 0.5;
    double duration = 0.2;
    double wait = 0.3;
};

struct PriorityLimits {        // межі для нормування параметрів до [0;1]
    double maxImportance = 5.0;
    double maxDurationSec = 600.0;
    double maxWaitMinutes = 480.0;
};

class PriorityStrategy {
public:
    virtual ~PriorityStrategy() = default;
    virtual double calculate(const PriorityInput& in) const = 0;
    virtual std::string name() const = 0;
};

class MaxNormalizedPriority final : public PriorityStrategy {
public:
    explicit MaxNormalizedPriority(PriorityLimits limits = {}) : limits_(limits) {}
    double calculate(const PriorityInput& in) const override;
    std::string name() const override { return "MaxNormalized"; }
private:
    PriorityLimits limits_;
};

class WeightedSumPriority final : public PriorityStrategy {
public:
    explicit WeightedSumPriority(PriorityWeights weights = {}) : weights_(weights) {}
    double calculate(const PriorityInput& in) const override;
    std::string name() const override { return "WeightedSum"; }
private:
    PriorityWeights weights_;
};

class NormalizedWeightedPriority final : public PriorityStrategy {
public:
    explicit NormalizedWeightedPriority(PriorityWeights weights = {}, PriorityLimits limits = {})
        : weights_(weights), limits_(limits) {}
    double calculate(const PriorityInput& in) const override;
    std::string name() const override { return "NormalizedWeightedSum"; }
private:
    PriorityWeights weights_;
    PriorityLimits limits_;
};

// Вибір алгоритму за назвою: "max", "weighted", "normalized"
std::unique_ptr<PriorityStrategy> makePriorityStrategy(const std::string& kind);

// Вхідні параметри з сутності; час очікування = referenceTime - eventTime
PriorityInput makePriorityInput(const RegisteredEvent& event, const std::string& referenceTime);

// Контекст: зберігає поточну стратегію й дозволяє міняти її під час виконання
class PriorityCalculator {
public:
    explicit PriorityCalculator(std::unique_ptr<PriorityStrategy> strategy);
    void setStrategy(std::unique_ptr<PriorityStrategy> strategy);
    const PriorityStrategy& strategy() const { return *strategy_; }
    double priorityOf(const RegisteredEvent& event, const std::string& referenceTime) const;

private:
    std::unique_ptr<PriorityStrategy> strategy_;
};
