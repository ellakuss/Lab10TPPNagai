#include "event_state.hpp"
#include <gtest/gtest.h>

TEST(StatePattern, HappyPathRegisteredVerifiedProcessed) {
    EventContext ctx = EventContext::fromStatus(EventStatus::Registered);
    EXPECT_EQ(ctx.status(), "Registered");
    ctx.verify();
    EXPECT_EQ(ctx.status(), "Verified");
    ctx.process();
    EXPECT_EQ(ctx.status(), "Processed");
}

TEST(StatePattern, ProcessBeforeVerifyIsDeniedAndStateUnchanged) {
    EventContext ctx = EventContext::fromStatus(EventStatus::Registered);
    EXPECT_THROW(ctx.process(), InvalidTransitionError);
    EXPECT_EQ(ctx.status(), "Registered");
}

TEST(StatePattern, VerifyTwiceIsDenied) {
    EventContext ctx = EventContext::fromStatus(EventStatus::Verified);
    EXPECT_THROW(ctx.verify(), InvalidTransitionError);
    EXPECT_EQ(ctx.status(), "Verified");
}

TEST(StatePattern, RejectAllowedFromRegisteredAndVerified) {
    EventContext a = EventContext::fromStatus(EventStatus::Registered);
    a.reject();
    EXPECT_EQ(a.status(), "Rejected");

    EventContext b = EventContext::fromStatus(EventStatus::Verified);
    b.reject();
    EXPECT_EQ(b.status(), "Rejected");
}

TEST(StatePattern, FinalStatesDenyEveryAction) {
    for (const char* st : { EventStatus::Processed, EventStatus::Rejected }) {
        for (EventAction act : { EventAction::Verify, EventAction::Process, EventAction::Reject }) {
            EventContext ctx = EventContext::fromStatus(st);
            EXPECT_THROW(ctx.apply(act), InvalidTransitionError) << st << " / " << toString(act);
            EXPECT_EQ(ctx.status(), st);
        }
    }
}

TEST(StatePattern, ApplyDispatchesToCorrectOperation) {
    EventContext ctx = EventContext::fromStatus(EventStatus::Registered);
    ctx.apply(EventAction::Verify);
    EXPECT_EQ(ctx.status(), "Verified");
    ctx.apply(EventAction::Process);
    EXPECT_EQ(ctx.status(), "Processed");
}

TEST(StatePattern, UnknownStatusThrows) {
    EXPECT_THROW(EventContext::fromStatus("Archived"), std::invalid_argument);
    EXPECT_THROW(EventContext(nullptr), std::invalid_argument);
}

TEST(StatePattern, ErrorMessageNamesStateAndAction) {
    EventContext ctx = EventContext::fromStatus(EventStatus::Rejected);
    try {
        ctx.verify();
        FAIL() << "exception expected";
    }
    catch (const InvalidTransitionError& e) {
        const std::string msg = e.what();
        EXPECT_NE(msg.find("verify"), std::string::npos);
        EXPECT_NE(msg.find("Rejected"), std::string::npos);
    }
}
