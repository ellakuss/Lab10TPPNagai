#pragma once
#include "models.hpp"
#include <vector>

// Repository історії станів. Методи віртуальні, щоб у тестах можна було
// підмінити репозиторій й змоделювати збій під час транзакції.
class EventHistoryRepository {
public:
    virtual ~EventHistoryRepository() = default;
    virtual int add(const EventStatusHistory&);
    virtual std::vector<EventStatusHistory> getByEvent(int eventId);
    virtual int countAll();
};
