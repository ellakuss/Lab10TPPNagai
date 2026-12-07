#include "event_state.hpp"
#include <utility>

std::string toString(EventAction action) {
    switch (action) {
    case EventAction::Verify:  return "verify";
    case EventAction::Process: return "process";
    case EventAction::Reject:  return "reject";
    }
    return "unknown";
}

InvalidTransitionError::InvalidTransitionError(const std::string& from, EventAction action)
    : std::logic_error("Action '" + toString(action) + "' is not allowed in state '" + from + "'") {}

// ---- Registered ----
void RegisteredState::verify(EventContext& ctx) {
    ctx.setState(std::make_unique<VerifiedState>());
}
void RegisteredState::process(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Process);   // спочатку потрібна перевірка
}
void RegisteredState::reject(EventContext& ctx) {
    ctx.setState(std::make_unique<RejectedState>());
}

// ---- Verified ----
void VerifiedState::verify(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Verify);
}
void VerifiedState::process(EventContext& ctx) {
    ctx.setState(std::make_unique<ProcessedState>());
}
void VerifiedState::reject(EventContext& ctx) {
    ctx.setState(std::make_unique<RejectedState>());
}

// ---- Processed (кінцевий) ----
void ProcessedState::verify(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Verify);
}
void ProcessedState::process(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Process);
}
void ProcessedState::reject(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Reject);
}

// ---- Rejected (кінцевий) ----
void RejectedState::verify(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Verify);
}
void RejectedState::process(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Process);
}
void RejectedState::reject(EventContext&) {
    throw InvalidTransitionError(name(), EventAction::Reject);
}

std::unique_ptr<EventState> makeState(const std::string& status) {
    if (status == EventStatus::Registered) return std::make_unique<RegisteredState>();
    if (status == EventStatus::Verified)   return std::make_unique<VerifiedState>();
    if (status == EventStatus::Processed)  return std::make_unique<ProcessedState>();
    if (status == EventStatus::Rejected)   return std::make_unique<RejectedState>();
    throw std::invalid_argument("Unknown event status: '" + status + "'");
}

EventContext::EventContext(std::unique_ptr<EventState> initial) : state_(std::move(initial)) {
    if (!state_) throw std::invalid_argument("Initial state must not be null");
}

EventContext EventContext::fromStatus(const std::string& status) {
    return EventContext(makeState(status));
}

void EventContext::setState(std::unique_ptr<EventState> next) {
    if (!next) throw std::invalid_argument("State must not be null");
    state_ = std::move(next);
}

void EventContext::apply(EventAction action) {
    switch (action) {
    case EventAction::Verify:  verify();  break;
    case EventAction::Process: process(); break;
    case EventAction::Reject:  reject();  break;
    }
}
