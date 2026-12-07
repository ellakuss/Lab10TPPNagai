#include "camera_journal_repository.hpp"
#include "camera_repository.hpp"
#include "database.hpp"
#include "event_history_repository.hpp"
#include "event_repository.hpp"
#include "observers.hpp"
#include "surveillance_facade.hpp"
#include "test_helpers.hpp"
#include <gtest/gtest.h>
#include <memory>

namespace {
    // Репозиторій історії, який можна змусити "впасти" (імітація збою посеред транзакції)
    class FailingHistoryRepository final : public EventHistoryRepository {
    public:
        int add(const EventStatusHistory& h) override {
            if (failing) throw std::runtime_error("history write failed");
            return EventHistoryRepository::add(h);
        }
        bool failing = false;
    };

    SurveillanceFacade::Clock fixedClock() {
        return [] { return std::string("2026-11-17 15:00:00"); };
    }
}

class FacadeTest : public ::testing::Test {
protected:
    void SetUp() override {
        seedDatabase();                                    // чиста БД: 5 камер, 15 подій
        cameraId = CameraRepository().getAll().front().id;
    }
    int registerEvent(SurveillanceFacade& f, int severity = 2) {
        return f.registerEvent({ cameraId, "motion", severity, "2026-11-17 14:00:00", "test", 30 });
    }

    EventRepository events;
    FailingHistoryRepository history;
    CameraJournalRepository journal;
    int cameraId = 0;
};

TEST_F(FacadeTest, RegisterStoresEventHistoryAndNotifies) {
    SurveillanceFacade f(events, history, fixedClock());
    auto rec = std::make_shared<RecordingObserver>();
    f.subscribe(rec);

    const int id = registerEvent(f);
    const auto ev = events.getById(id);
    ASSERT_TRUE(ev.has_value());
    EXPECT_EQ(ev->status, "Registered");

    const auto h = f.historyOf(id);
    ASSERT_EQ(h.size(), 1u);
    EXPECT_EQ(h[0].oldStatus, "-");
    EXPECT_EQ(h[0].newStatus, "Registered");

    ASSERT_EQ(rec->received.size(), 1u);
    EXPECT_EQ(rec->received[0].type, DomainEventType::EventRegistered);
    EXPECT_EQ(rec->received[0].eventId, id);
}

TEST_F(FacadeTest, RegisterWithUnknownCameraRollsBackEverything) {
    SurveillanceFacade f(events, history, fixedClock());
    auto rec = std::make_shared<RecordingObserver>();
    f.subscribe(rec);
    const int eventsBefore = events.countAll();
    const int historyBefore = history.countAll();

    EXPECT_ANY_THROW(f.registerEvent({ 999999, "motion", 2, "2026-11-17 14:00:00", "bad", 5 }));

    EXPECT_EQ(events.countAll(), eventsBefore);
    EXPECT_EQ(history.countAll(), historyBefore);
    EXPECT_TRUE(rec->received.empty());                    // відкат -> сповіщень немає
}

TEST_F(FacadeTest, RegisterValidatesInput) {
    SurveillanceFacade f(events, history, fixedClock());
    EXPECT_THROW(f.registerEvent({ cameraId, "motion", 0, "2026-11-17 14:00:00", "x", 1 }), std::invalid_argument);
    EXPECT_THROW(f.registerEvent({ cameraId, "motion", 6, "2026-11-17 14:00:00", "x", 1 }), std::invalid_argument);
    EXPECT_THROW(f.registerEvent({ cameraId, "motion", 3, "yesterday", "x", 1 }), std::invalid_argument);
}

TEST_F(FacadeTest, FullLifecycleIsRecordedInHistory) {
    SurveillanceFacade f(events, history, fixedClock());
    const int id = registerEvent(f);
    f.verifyEvent(id, "checked");
    f.processEvent(id, "done");

    EXPECT_EQ(events.getById(id)->status, "Processed");
    const auto h = f.historyOf(id);
    ASSERT_EQ(h.size(), 3u);
    EXPECT_EQ(h[1].oldStatus, "Registered");
    EXPECT_EQ(h[1].newStatus, "Verified");
    EXPECT_EQ(h[1].comment, "checked");
    EXPECT_EQ(h[2].newStatus, "Processed");
    EXPECT_EQ(h[2].changedAt, "2026-11-17 15:00:00");
}

TEST_F(FacadeTest, InvalidTransitionChangesNothing) {
    SurveillanceFacade f(events, history, fixedClock());
    const int id = registerEvent(f);

    EXPECT_THROW(f.processEvent(id), InvalidTransitionError);   // спочатку потрібна перевірка

    EXPECT_EQ(events.getById(id)->status, "Registered");
    EXPECT_EQ(f.historyOf(id).size(), 1u);                      // лише запис про реєстрацію
}

TEST_F(FacadeTest, RejectedEventIsFinal) {
    SurveillanceFacade f(events, history, fixedClock());
    const int id = registerEvent(f);
    f.rejectEvent(id, "false alarm");
    EXPECT_EQ(events.getById(id)->status, "Rejected");
    EXPECT_THROW(f.verifyEvent(id), InvalidTransitionError);
    EXPECT_THROW(f.processEvent(id), InvalidTransitionError);
    EXPECT_EQ(f.historyOf(id).size(), 2u);
}

TEST_F(FacadeTest, UnknownEventThrowsNotFound) {
    SurveillanceFacade f(events, history, fixedClock());
    EXPECT_THROW(f.verifyEvent(999999), EventNotFoundError);
}

TEST_F(FacadeTest, HistoryFailureRollsBackStatusChange) {
    SurveillanceFacade f(events, history, fixedClock());
    const int id = registerEvent(f);
    const int historyBefore = history.countAll();

    history.failing = true;                                     // збій на другому кроці транзакції
    EXPECT_THROW(f.verifyEvent(id), std::runtime_error);
    history.failing = false;

    EXPECT_EQ(events.getById(id)->status, "Registered");        // UPDATE відкотився
    EXPECT_EQ(history.countAll(), historyBefore);
}

TEST_F(FacadeTest, CriticalVerificationPublishesCriticalEvent) {
    SurveillanceFacade f(events, history, fixedClock());
    auto rec = std::make_shared<RecordingObserver>();
    f.subscribe(rec);

    const int critical = registerEvent(f, 5);
    f.verifyEvent(critical);
    const int minor = registerEvent(f, 3);
    f.verifyEvent(minor);

    ASSERT_EQ(rec->received.size(), 3u);        // Registered, Critical, Registered
    EXPECT_EQ(rec->received[0].type, DomainEventType::EventRegistered);
    EXPECT_EQ(rec->received[1].type, DomainEventType::CriticalEventConfirmed);
    EXPECT_EQ(rec->received[1].eventId, critical);
    EXPECT_EQ(rec->received[2].type, DomainEventType::EventRegistered);
}

TEST_F(FacadeTest, FailedTransitionDoesNotPublish) {
    SurveillanceFacade f(events, history, fixedClock());
    const int id = registerEvent(f, 5);
    auto rec = std::make_shared<RecordingObserver>();
    f.subscribe(rec);
    EXPECT_THROW(f.processEvent(id), InvalidTransitionError);
    EXPECT_TRUE(rec->received.empty());
}

TEST_F(FacadeTest, JournalAndWarningSubscribersWorkIndependently) {
    SurveillanceFacade f(events, history, fixedClock());
    auto journalObs = std::make_shared<CameraJournalObserver>(journal);
    auto warnings = std::make_shared<WarningSystemObserver>([](const std::string&) {});
    f.subscribe(journalObs);
    f.subscribe(warnings);

    const int a = registerEvent(f, 5);
    f.verifyEvent(a);
    EXPECT_EQ(journal.getByCamera(cameraId).size(), 2u);        // реєстрація + критична подія
    EXPECT_EQ(warnings->warnings().size(), 1u);

    f.unsubscribe(warnings);                                    // відключення одного підписника
    const int b = registerEvent(f, 4);
    f.verifyEvent(b);
    EXPECT_EQ(journal.getByCamera(cameraId).size(), 4u);        // журнал працює далі
    EXPECT_EQ(warnings->warnings().size(), 1u);                 // попереджень більше немає
}

TEST_F(FacadeTest, RankEventsFollowsStrategyAndSkipsFinalStates) {
    SurveillanceFacade f(events, history, fixedClock());
    const std::string now = "2026-11-17 14:00:00";

    f.setPriorityStrategy(makePriorityStrategy("max"));
    EXPECT_EQ(f.priorityStrategyName(), "MaxNormalized");
    const auto ranked = f.rankEvents(now, 5);
    ASSERT_EQ(ranked.size(), 5u);
    for (std::size_t i = 1; i < ranked.size(); ++i)
        EXPECT_GE(ranked[i - 1].priority, ranked[i].priority);

    const int topId = ranked.front().event.id;
    f.rejectEvent(topId);
    for (const auto& r : f.rankEvents(now, 15))
        EXPECT_NE(r.event.id, topId);                           // відхилена подія зникла з черги

    f.setPriorityStrategy(makePriorityStrategy("weighted"));
    EXPECT_EQ(f.priorityStrategyName(), "WeightedSum");
}

TEST_F(FacadeTest, RemovingCameraRemovesDependentRows) {
    SurveillanceFacade f(events, history, fixedClock());
    CameraRepository cameras;
    const int cam = cameras.add({ 0, "Temp camera", "Lab", "10.0.0.1", "active" });
    const int id = f.registerEvent({ cam, "motion", 2, "2026-11-17 14:00:00", "temp", 10 });
    f.verifyEvent(id);

    EXPECT_TRUE(cameras.remove(cam));
    EXPECT_FALSE(events.getById(id).has_value());
    EXPECT_TRUE(history.getByEvent(id).empty());
}
