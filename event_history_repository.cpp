#include "event_history_repository.hpp"
#include "database.hpp"

int EventHistoryRepository::add(const EventStatusHistory& h) {
    return static_cast<int>(getStorage().insert(h));
}

std::vector<EventStatusHistory> EventHistoryRepository::getByEvent(int eventId) {
    return getStorage().get_all<EventStatusHistory>(
        sqlite_orm::where(sqlite_orm::c(&EventStatusHistory::eventId) == eventId),
        sqlite_orm::order_by(&EventStatusHistory::id));
}

int EventHistoryRepository::countAll() {
    return static_cast<int>(getStorage().count<EventStatusHistory>());
}
