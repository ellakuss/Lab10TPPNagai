#include "camera_journal_repository.hpp"
#include "database.hpp"
#include "demo.hpp"
#include "event_history_repository.hpp"
#include "event_repository.hpp"
#include "observers.hpp"
#include "surveillance_facade.hpp"
#include <exception>
#include <iostream>
#include <memory>

int main() {
    try {
        initializeDatabase();
        seedDatabase();

        std::cout << "VIDEO SURVEILLANCE - LAB 10, VARIANT 12 (State, Strategy, Observer, Facade)\n";
        std::cout << "Seed: cameras=" << getStorage().count<Camera>()
            << ", events=" << getStorage().count<RegisteredEvent>() << "\n";

        EventRepository events;
        EventHistoryRepository history;
        CameraJournalRepository journal;

        SurveillanceFacade facade(events, history);

        // Підписники живуть у main (shared_ptr); видавець тримає лише weak_ptr
        auto journalObserver = std::make_shared<CameraJournalObserver>(journal);
        auto warningObserver = std::make_shared<WarningSystemObserver>();
        facade.subscribe(journalObserver);
        facade.subscribe(warningObserver);

        runStrategyDemo(facade);
        runStateDemo(facade, events);
        runObserverDemo(facade, events, journal, warningObserver);

        std::cout << "\nPROGRAM FINISHED\n";
    }
    catch (const std::exception& e) {
        std::cerr << "ERROR: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
