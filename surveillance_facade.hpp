#pragma once
// ========================= Додатковий патерн FACADE =========================
// SurveillanceFacade - єдина точка входу до підсистем: Repository, State (стани),
// Strategy (пріоритет), Observer (сповіщення) та транзакції SQLite.
// Клієнтський код (main, тести) не працює з цими підсистемами окремо.
#include "event_history_repository.hpp"
#include "event_observer.hpp"
#include "event_repository.hpp"
#include "event_state.hpp"
#include "priority_strategy.hpp"
#include "time_utils.hpp"
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

struct NewEvent {
    int cameraId = 0;
    std::string eventType;
    int severity = 1;               // 1..5
    std::string eventTime;          // "YYYY-MM-DD HH:MM:SS"
    std::string description;
    int durationSec = 0;
};

struct RankedEvent {
    RegisteredEvent event;
    double priority = 0;
};

class EventNotFoundError : public std::runtime_error {
public:
    explicit EventNotFoundError(int id) : std::runtime_error("Event not found: id=" + std::to_string(id)) {}
};

class SurveillanceFacade {
public:
    using Clock = std::function<std::string()>;

    SurveillanceFacade(EventRepository& events, EventHistoryRepository& history,
                       Clock clock = &currentTimestamp);

    // --- Observer ---
    bool subscribe(const std::shared_ptr<Observer>& observer) { return publisher_.subscribe(observer); }
    bool unsubscribe(const std::shared_ptr<Observer>& observer) { return publisher_.unsubscribe(observer); }

    // --- State + транзакції ---
    int registerEvent(const NewEvent& data);                                   // -> Registered
    void verifyEvent(int eventId, const std::string& comment = "");            // -> Verified
    void processEvent(int eventId, const std::string& comment = "");          // -> Processed
    void rejectEvent(int eventId, const std::string& comment = "");           // -> Rejected
    std::vector<EventStatusHistory> historyOf(int eventId);

    // --- Strategy ---
    void setPriorityStrategy(std::unique_ptr<PriorityStrategy> strategy);
    std::string priorityStrategyName() const;
    std::vector<RankedEvent> rankEvents(const std::string& referenceTime, std::size_t top);

private:
    void changeStatus(int eventId, EventAction action, const std::string& comment);

    EventRepository& events_;
    EventHistoryRepository& history_;
    Clock clock_;
    EventPublisher publisher_;
    PriorityCalculator calculator_;
};
