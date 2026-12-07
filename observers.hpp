#pragma once
#include "camera_journal_repository.hpp"
#include "event_observer.hpp"
#include <functional>
#include <string>
#include <vector>

// Підписник 1: журнал камери. Зберігає кожну подію в БД через Repository.
class CameraJournalObserver final : public Observer {
public:
    explicit CameraJournalObserver(CameraJournalRepository& repo) : repo_(repo) {}
    void update(const DomainEvent& event) override;
private:
    CameraJournalRepository& repo_;
};

// Підписник 2: система попереджень. Реагує лише на підтвердження критичної події.
class WarningSystemObserver final : public Observer {
public:
    using Sink = std::function<void(const std::string&)>;
    explicit WarningSystemObserver(Sink sink = nullptr);     // за замовчуванням - вивід у консоль
    void update(const DomainEvent& event) override;
    const std::vector<std::string>& warnings() const { return warnings_; }
private:
    Sink sink_;
    std::vector<std::string> warnings_;
};
