#pragma once
#include <string>

struct Camera {
    int id = 0;
    std::string name, location, ipAddress, status;
};

// Лаба 10: додано поля status (стан для патерну State) та durationSec
// (тривалість події, вхідний параметр для патерну Strategy).
// Нові поля стоять в кінці, тому ініціалізація з лаби 8 залишається коректною.
struct RegisteredEvent {
    int id = 0;
    int cameraId = 0;
    std::string eventType;
    int severity = 0;
    std::string eventTime, description;
    std::string status = "Registered";
    int durationSec = 0;
};

// Історія змін стану події (патерн State + транзакції)
struct EventStatusHistory {
    int id = 0;
    int eventId = 0;
    std::string oldStatus, newStatus, changedAt, comment;
};

// Журнал камери (підписник патерну Observer зберігає записи через Repository)
struct CameraJournalEntry {
    int id = 0;
    int cameraId = 0;
    int eventId = 0;
    std::string entryType, message, createdAt;
};
