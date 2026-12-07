#include "demo.hpp"
#include "camera_repository.hpp"
#include <iomanip>
#include <iostream>

namespace {
    constexpr const char* kReferenceTime = "2026-11-17 13:30:00";

    void printHistory(SurveillanceFacade& facade, int eventId) {
        for (const auto& h : facade.historyOf(eventId))
            std::cout << "    history: " << h.oldStatus << " -> " << h.newStatus
                      << " | " << h.comment << "\n";
    }

    // Виконати дію й показати результат (в т.ч. відхилений перехід)
    template <class Action>
    void attempt(const char* label, Action action) {
        try {
            action();
            std::cout << "  OK   " << label << "\n";
        }
        catch (const InvalidTransitionError& e) {
            std::cout << "  DENY " << label << " -> " << e.what() << "\n";
        }
    }
}

// ------------------------------------------------------------ STRATEGY
void runStrategyDemo(SurveillanceFacade& facade) {
    std::cout << "\n=== STRATEGY: event priority (reference time " << kReferenceTime << ") ===\n";
    const char* kinds[] = { "max", "weighted", "normalized" };

    for (const char* kind : kinds) {
        facade.setPriorityStrategy(makePriorityStrategy(kind));    // заміна алгоритму під час роботи
        std::cout << "Strategy: " << facade.priorityStrategyName() << " - top 3 events\n";
        for (const auto& r : facade.rankEvents(kReferenceTime, 3))
            std::cout << "  #" << r.event.id << " " << std::left << std::setw(10) << r.event.eventType
                      << " severity=" << r.event.severity
                      << " duration=" << std::setw(4) << r.event.durationSec << "s"
                      << " priority=" << std::fixed << std::setprecision(2) << r.priority << "\n";
    }
    facade.setPriorityStrategy(makePriorityStrategy("normalized"));
}

// ------------------------------------------------------------ STATE
void runStateDemo(SurveillanceFacade& facade, EventRepository& events) {
    std::cout << "\n=== STATE: event lifecycle ===\n";
    CameraRepository cameras;
    const int camId = cameras.getAll().front().id;

    // Сценарій 1: Registered -> Verified -> Processed
    const int a = facade.registerEvent({ camId, "motion", 2, "2026-11-17 14:00:00", "Lifecycle demo A", 25 });
    std::cout << "Event #" << a << " registered, status=" << events.getById(a)->status << "\n";
    attempt("process before verify", [&] { facade.processEvent(a); });
    attempt("verify",                [&] { facade.verifyEvent(a, "Checked by operator"); });
    attempt("verify again",          [&] { facade.verifyEvent(a); });
    attempt("process",               [&] { facade.processEvent(a, "Handled"); });
    attempt("reject after processing", [&] { facade.rejectEvent(a); });
    std::cout << "  final status=" << events.getById(a)->status << "\n";
    printHistory(facade, a);

    // Сценарій 2: Registered -> Rejected
    const int b = facade.registerEvent({ camId, "object", 1, "2026-11-17 14:05:00", "Lifecycle demo B", 10 });
    attempt("reject",  [&] { facade.rejectEvent(b, "False alarm"); });
    attempt("verify rejected event", [&] { facade.verifyEvent(b); });
    std::cout << "  final status=" << events.getById(b)->status << "\n";
    printHistory(facade, b);

    // Атомарність: подія з неіснуючою камерою -> ROLLBACK події та історії
    const int eventsBefore = events.countAll();
    try {
        facade.registerEvent({ 999999, "motion", 2, "2026-11-17 14:10:00", "Bad camera", 5 });
    }
    catch (const std::exception& e) {
        std::cout << "Atomicity check: " << e.what() << "\n";
    }
    std::cout << "  events before=" << eventsBefore << ", after=" << events.countAll()
              << (eventsBefore == events.countAll() ? "  -> ROLLBACK verified\n" : "  -> NOT rolled back!\n");
}

// ------------------------------------------------------------ OBSERVER
void runObserverDemo(SurveillanceFacade& facade, EventRepository& events,
                     CameraJournalRepository& journal,
                     const std::shared_ptr<WarningSystemObserver>& warnings) {
    std::cout << "\n=== OBSERVER: notifications ===\n";
    CameraRepository cameras;
    const int camId = cameras.getAll().front().id;

    std::cout << "[1] both subscribers active\n";
    const int e1 = facade.registerEvent({ camId, "intrusion", 5, "2026-11-17 14:20:00", "Door forced", 90 });
    facade.verifyEvent(e1, "Confirmed on video");          // критична -> CriticalEventConfirmed
    const int e2 = facade.registerEvent({ camId, "motion", 2, "2026-11-17 14:25:00", "Minor movement", 15 });
    facade.verifyEvent(e2);                                // не критична -> попередження немає
    std::cout << "  journal entries for camera: " << journal.getByCamera(camId).size()
              << ", warnings: " << warnings->warnings().size() << "\n";

    std::cout << "[2] warning system unsubscribed\n";
    facade.unsubscribe(warnings);
    const int e3 = facade.registerEvent({ camId, "intrusion", 4, "2026-11-17 14:30:00", "Fence cut", 120 });
    facade.verifyEvent(e3);
    std::cout << "  journal entries for camera: " << journal.getByCamera(camId).size()
              << ", warnings: " << warnings->warnings().size() << " (unchanged)\n";

    std::cout << "[3] journal content (last entries)\n";
    for (const auto& j : journal.getByCamera(camId))
        std::cout << "  " << j.entryType << " | event #" << j.eventId << " | " << j.message << "\n";
    facade.subscribe(warnings);   // повернути підписку для коректного завершення демо
    (void)events;
}
