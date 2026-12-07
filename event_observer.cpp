#include "event_observer.hpp"
#include <algorithm>
#include <exception>
#include <iostream>

std::string toString(DomainEventType type) {
    switch (type) {
    case DomainEventType::EventRegistered:        return "EventRegistered";
    case DomainEventType::CriticalEventConfirmed: return "CriticalEventConfirmed";
    }
    return "Unknown";
}

bool EventPublisher::subscribe(const std::shared_ptr<Observer>& observer) {
    if (!observer) return false;
    std::erase_if(observers_, [](const std::weak_ptr<Observer>& w) { return w.expired(); });
    const bool exists = std::any_of(observers_.begin(), observers_.end(),
        [&](const std::weak_ptr<Observer>& w) { return w.lock() == observer; });
    if (exists) return false;
    observers_.push_back(observer);
    return true;
}

bool EventPublisher::unsubscribe(const std::shared_ptr<Observer>& observer) {
    const auto before = observers_.size();
    std::erase_if(observers_, [&](const std::weak_ptr<Observer>& w) {
        const auto p = w.lock();
        return !p || p == observer;
    });
    return observers_.size() != before;
}

std::size_t EventPublisher::publish(const DomainEvent& event) {
    std::erase_if(observers_, [](const std::weak_ptr<Observer>& w) { return w.expired(); });
    std::size_t delivered = 0;
    for (const auto& item : observers_) {
        if (const auto observer = item.lock()) {
            try {
                observer->update(event);
                ++delivered;
            }
            catch (const std::exception& e) {
                std::cerr << "Observer error (" << toString(event.type) << "): " << e.what() << "\n";
            }
        }
    }
    return delivered;
}

std::size_t EventPublisher::subscriberCount() const {
    return static_cast<std::size_t>(std::count_if(observers_.begin(), observers_.end(),
        [](const std::weak_ptr<Observer>& w) { return !w.expired(); }));
}
