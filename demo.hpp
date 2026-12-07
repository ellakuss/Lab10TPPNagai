#pragma once
#include "camera_journal_repository.hpp"
#include "event_repository.hpp"
#include "observers.hpp"
#include "surveillance_facade.hpp"
#include <memory>

void runStrategyDemo(SurveillanceFacade& facade);
void runStateDemo(SurveillanceFacade& facade, EventRepository& events);
void runObserverDemo(SurveillanceFacade& facade, EventRepository& events,
                     CameraJournalRepository& journal,
                     const std::shared_ptr<WarningSystemObserver>& warnings);
