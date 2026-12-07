#include "observers.hpp"
#include <iostream>
#include <utility>

void CameraJournalObserver::update(const DomainEvent& e) {
    CameraJournalEntry entry;
    entry.cameraId = e.cameraId;
    entry.eventId = e.eventId;
    entry.entryType = toString(e.type);
    entry.message = e.eventType + " (severity " + std::to_string(e.severity) + "): " + e.description;
    entry.createdAt = e.occurredAt;
    repo_.add(entry);
}

WarningSystemObserver::WarningSystemObserver(Sink sink) : sink_(std::move(sink)) {
    if (!sink_) sink_ = [](const std::string& m) { std::cout << "  [ALERT] " << m << "\n"; };
}

void WarningSystemObserver::update(const DomainEvent& e) {
    if (e.type != DomainEventType::CriticalEventConfirmed) return;   // інші події ігноруються
    const std::string message = "Critical event #" + std::to_string(e.eventId) +
        " on camera #" + std::to_string(e.cameraId) + ": " + e.eventType +
        " (severity " + std::to_string(e.severity) + ")";
    warnings_.push_back(message);
    sink_(message);
}
