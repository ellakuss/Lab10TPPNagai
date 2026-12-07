#pragma once
#include "event_observer.hpp"
#include <stdexcept>
#include <vector>

// Підписник, що запам'ятовує всі отримані події
class RecordingObserver final : public Observer {
public:
    void update(const DomainEvent& e) override { received.push_back(e); }
    std::vector<DomainEvent> received;
};

// Підписник, що завжди кидає виняток
class ThrowingObserver final : public Observer {
public:
    void update(const DomainEvent&) override { throw std::runtime_error("subscriber failure"); }
};
