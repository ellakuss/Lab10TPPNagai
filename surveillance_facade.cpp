#include "surveillance_facade.hpp"
#include "database.hpp"
#include "time_utils.hpp"
#include <algorithm>
#include <optional>
#include <utility>

SurveillanceFacade::SurveillanceFacade(EventRepository& events, EventHistoryRepository& history,
                                       Clock clock)
    : events_(events), history_(history), clock_(std::move(clock)),
      calculator_(std::make_unique<NormalizedWeightedPriority>()) {}

int SurveillanceFacade::registerEvent(const NewEvent& data) {
    if (data.severity < 1 || data.severity > 5)
        throw std::invalid_argument("Severity must be in range 1..5");
    if (!parseTimestamp(data.eventTime))
        throw std::invalid_argument("Invalid event time (expected YYYY-MM-DD HH:MM:SS)");

    RegisteredEvent ev;
    ev.cameraId = data.cameraId;
    ev.eventType = data.eventType;
    ev.severity = data.severity;
    ev.eventTime = data.eventTime;
    ev.description = data.description;
    ev.status = EventStatus::Registered;
    ev.durationSec = data.durationSec;

    const std::string now = clock_();

    // Подія й перший запис історії - одна транзакція.
    // Помилка (наприклад, неіснуюча камера -> порушення FK) скасовує обидві операції.
    runInTransaction([&] {
        ev.id = events_.add(ev);
        history_.add(EventStatusHistory{ 0, ev.id, "-", EventStatus::Registered, now, "Event registered" });
        return true;
    });

    // Сповіщення - ПІСЛЯ успішного COMMIT, щоб підписники не отримали подію, яку відкотили.
    DomainEvent notice;
    notice.type = DomainEventType::EventRegistered;
    notice.eventId = ev.id;
    notice.cameraId = ev.cameraId;
    notice.severity = ev.severity;
    notice.eventType = ev.eventType;
    notice.description = ev.description;
    notice.occurredAt = now;
    publisher_.publish(notice);
    return ev.id;
}

void SurveillanceFacade::verifyEvent(int id, const std::string& c)  { changeStatus(id, EventAction::Verify, c); }
void SurveillanceFacade::processEvent(int id, const std::string& c) { changeStatus(id, EventAction::Process, c); }
void SurveillanceFacade::rejectEvent(int id, const std::string& c)  { changeStatus(id, EventAction::Reject, c); }

void SurveillanceFacade::changeStatus(int eventId, EventAction action, const std::string& comment) {
    std::optional<RegisteredEvent> changed;
    const std::string now = clock_();

    runInTransaction([&] {
        auto ev = events_.getById(eventId);
        if (!ev) throw EventNotFoundError(eventId);

        const std::string oldStatus = ev->status;
        EventContext ctx = EventContext::fromStatus(oldStatus);
        ctx.apply(action);                       // InvalidTransitionError -> ROLLBACK, історія не пишеться

        events_.updateStatus(eventId, ctx.status());
        history_.add(EventStatusHistory{ 0, eventId, oldStatus, ctx.status(), now, comment });

        ev->status = ctx.status();
        changed = ev;
        return true;
    });

    if (!changed) return;
    if (action == EventAction::Verify && changed->severity >= kCriticalSeverity) {
        DomainEvent notice;
        notice.type = DomainEventType::CriticalEventConfirmed;
        notice.eventId = changed->id;
        notice.cameraId = changed->cameraId;
        notice.severity = changed->severity;
        notice.eventType = changed->eventType;
        notice.description = changed->description;
        notice.occurredAt = now;
        publisher_.publish(notice);
    }
}

std::vector<EventStatusHistory> SurveillanceFacade::historyOf(int eventId) {
    return history_.getByEvent(eventId);
}

void SurveillanceFacade::setPriorityStrategy(std::unique_ptr<PriorityStrategy> strategy) {
    calculator_.setStrategy(std::move(strategy));
}

std::string SurveillanceFacade::priorityStrategyName() const {
    return calculator_.strategy().name();
}

std::vector<RankedEvent> SurveillanceFacade::rankEvents(const std::string& referenceTime,
                                                        std::size_t top) {
    std::vector<RankedEvent> ranked;
    for (const auto& ev : events_.getAll()) {
        // у черзі лише активні події (кінцеві стани не ранжуємо)
        if (ev.status != EventStatus::Registered && ev.status != EventStatus::Verified) continue;
        ranked.push_back({ ev, calculator_.priorityOf(ev, referenceTime) });
    }
    std::stable_sort(ranked.begin(), ranked.end(),
        [](const RankedEvent& a, const RankedEvent& b) { return a.priority > b.priority; });
    if (ranked.size() > top) ranked.resize(top);
    return ranked;
}
