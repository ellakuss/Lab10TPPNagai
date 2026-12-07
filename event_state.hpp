#pragma once
// ============================ Патерн STATE ============================
// Контекст    : EventContext      (зберігає поточний стан події відеоспостереження)
// Стан        : EventState        (спільний інтерфейс дій)
// Конкретні   : RegisteredState, VerifiedState, ProcessedState, RejectedState
//
// Допустимі переходи:
//   Registered --verify--> Verified --process--> Processed
//   Registered --reject--> Rejected
//   Verified   --reject--> Rejected
//   Processed, Rejected  - кінцеві стани (будь-яка дія -> InvalidTransitionError)
#include <memory>
#include <stdexcept>
#include <string>

namespace EventStatus {
    inline constexpr const char* Registered = "Registered";   // Зареєстрована
    inline constexpr const char* Verified    = "Verified";    // Перевірена
    inline constexpr const char* Processed   = "Processed";   // Опрацьована
    inline constexpr const char* Rejected    = "Rejected";    // Відхилена
}

enum class EventAction { Verify, Process, Reject };
std::string toString(EventAction action);

// Спроба виконати дію, недопустиму в поточному стані
class InvalidTransitionError : public std::logic_error {
public:
    InvalidTransitionError(const std::string& from, EventAction action);
};

class EventContext;

class EventState {
public:
    virtual ~EventState() = default;
    virtual void verify(EventContext& ctx) = 0;
    virtual void process(EventContext& ctx) = 0;
    virtual void reject(EventContext& ctx) = 0;
    virtual std::string name() const = 0;
};

class RegisteredState final : public EventState {
public:
    void verify(EventContext& ctx) override;
    void process(EventContext& ctx) override;
    void reject(EventContext& ctx) override;
    std::string name() const override { return EventStatus::Registered; }
};

class VerifiedState final : public EventState {
public:
    void verify(EventContext& ctx) override;
    void process(EventContext& ctx) override;
    void reject(EventContext& ctx) override;
    std::string name() const override { return EventStatus::Verified; }
};

class ProcessedState final : public EventState {
public:
    void verify(EventContext& ctx) override;
    void process(EventContext& ctx) override;
    void reject(EventContext& ctx) override;
    std::string name() const override { return EventStatus::Processed; }
};

class RejectedState final : public EventState {
public:
    void verify(EventContext& ctx) override;
    void process(EventContext& ctx) override;
    void reject(EventContext& ctx) override;
    std::string name() const override { return EventStatus::Rejected; }
};

// Відновлення об'єкта стану з рядка, збереженого в БД
std::unique_ptr<EventState> makeState(const std::string& status);

class EventContext {
public:
    explicit EventContext(std::unique_ptr<EventState> initial);
    static EventContext fromStatus(const std::string& status);

    void setState(std::unique_ptr<EventState> next);
    void verify()  { state_->verify(*this); }
    void process() { state_->process(*this); }
    void reject()  { state_->reject(*this); }
    void apply(EventAction action);

    std::string status() const { return state_->name(); }

private:
    std::unique_ptr<EventState> state_;   // контекст - єдиний власник стану
};
