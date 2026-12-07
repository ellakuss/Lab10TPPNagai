#include "observers.hpp"
#include "test_helpers.hpp"
#include <gtest/gtest.h>
#include <memory>

namespace {
    DomainEvent makeEvent(DomainEventType type, int id = 7, int severity = 5) {
        DomainEvent e;
        e.type = type;
        e.eventId = id;
        e.cameraId = 1;
        e.severity = severity;
        e.eventType = "intrusion";
        e.description = "test";
        e.occurredAt = "2026-11-17 15:00:00";
        return e;
    }
}

TEST(ObserverPattern, AllSubscribersReceiveEvent) {
    EventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    auto b = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.subscribe(b);

    EXPECT_EQ(pub.publish(makeEvent(DomainEventType::EventRegistered)), 2u);
    ASSERT_EQ(a->received.size(), 1u);
    ASSERT_EQ(b->received.size(), 1u);
    EXPECT_EQ(a->received[0].eventId, 7);
}

TEST(ObserverPattern, DuplicateSubscriptionIgnored) {
    EventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    EXPECT_TRUE(pub.subscribe(a));
    EXPECT_FALSE(pub.subscribe(a));
    EXPECT_FALSE(pub.subscribe(nullptr));
    pub.publish(makeEvent(DomainEventType::EventRegistered));
    EXPECT_EQ(a->received.size(), 1u);
}

TEST(ObserverPattern, UnsubscribeStopsNotifications) {
    EventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    auto b = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.subscribe(b);

    EXPECT_TRUE(pub.unsubscribe(a));
    EXPECT_FALSE(pub.unsubscribe(a));                       // повторне відключення
    EXPECT_EQ(pub.publish(makeEvent(DomainEventType::EventRegistered)), 1u);
    EXPECT_TRUE(a->received.empty());
    EXPECT_EQ(b->received.size(), 1u);
}

TEST(ObserverPattern, ResubscribeAfterUnsubscribeWorks) {
    EventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    pub.unsubscribe(a);
    EXPECT_TRUE(pub.subscribe(a));
    pub.publish(makeEvent(DomainEventType::EventRegistered));
    EXPECT_EQ(a->received.size(), 1u);
}

TEST(ObserverPattern, DestroyedSubscriberIsSkipped) {
    EventPublisher pub;
    auto a = std::make_shared<RecordingObserver>();
    pub.subscribe(a);
    EXPECT_EQ(pub.subscriberCount(), 1u);
    a.reset();                                              // видавець не продовжує життя підписника
    EXPECT_EQ(pub.subscriberCount(), 0u);
    EXPECT_EQ(pub.publish(makeEvent(DomainEventType::EventRegistered)), 0u);
}

TEST(ObserverPattern, FailingSubscriberDoesNotBlockOthers) {
    EventPublisher pub;
    auto bad = std::make_shared<ThrowingObserver>();
    auto good = std::make_shared<RecordingObserver>();
    pub.subscribe(bad);
    pub.subscribe(good);

    EXPECT_EQ(pub.publish(makeEvent(DomainEventType::EventRegistered)), 1u);
    EXPECT_EQ(good->received.size(), 1u);
}

TEST(ObserverPattern, WarningSystemReactsOnlyToCriticalEvents) {
    std::vector<std::string> sinkLog;
    auto warnings = std::make_shared<WarningSystemObserver>(
        [&](const std::string& m) { sinkLog.push_back(m); });

    warnings->update(makeEvent(DomainEventType::EventRegistered));
    EXPECT_TRUE(warnings->warnings().empty());

    warnings->update(makeEvent(DomainEventType::CriticalEventConfirmed, 42));
    ASSERT_EQ(warnings->warnings().size(), 1u);
    EXPECT_NE(warnings->warnings()[0].find("#42"), std::string::npos);
    EXPECT_EQ(sinkLog.size(), 1u);
}

TEST(ObserverPattern, EventTypeNames) {
    EXPECT_EQ(toString(DomainEventType::EventRegistered), "EventRegistered");
    EXPECT_EQ(toString(DomainEventType::CriticalEventConfirmed), "CriticalEventConfirmed");
}
