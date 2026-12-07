#pragma once
// =========================== Патерн OBSERVER ===========================
// Видавець     : EventPublisher
// Спостерігач  : Observer (інтерфейс)
// Події        : EventRegistered (реєстрація події),
//                CriticalEventConfirmed (підтвердження критичної події)
// Підписники   : CameraJournalObserver (журнал камери), WarningSystemObserver (система попереджень)
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

inline constexpr int kCriticalSeverity = 4;   // подія з severity >= 4 вважається критичною

enum class DomainEventType { EventRegistered, CriticalEventConfirmed };
std::string toString(DomainEventType type);

struct DomainEvent {
    DomainEventType type = DomainEventType::EventRegistered;
    int eventId = 0;
    int cameraId = 0;
    int severity = 0;
    std::string eventType;     // motion / person / intrusion ...
    std::string description;
    std::string occurredAt;
};

class Observer {
public:
    virtual ~Observer() = default;
    virtual void update(const DomainEvent& event) = 0;
};

class EventPublisher {
public:
    // false, якщо цей підписник уже зареєстрований
    bool subscribe(const std::shared_ptr<Observer>& observer);
    // true, якщо підписку знайдено й скасовано
    bool unsubscribe(const std::shared_ptr<Observer>& observer);
    // Повертає кількість підписників, які успішно опрацювали подію.
    // Виняток одного підписника не заважає іншим.
    std::size_t publish(const DomainEvent& event);
    std::size_t subscriberCount() const;

private:
    std::vector<std::weak_ptr<Observer>> observers_;   // видавець не володіє підписниками
};
