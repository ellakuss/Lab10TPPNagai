
#pragma once

#include <functional>
#include <string>
#include <sqlite_orm/sqlite_orm.h>
#include "models.hpp"

using namespace sqlite_orm;

inline auto createStorage(const std::string& file) {
    return make_storage(file,
        make_table("cameras",
            make_column("id", &Camera::id, primary_key().autoincrement()),
            make_column("name", &Camera::name),
            make_column("location", &Camera::location),
            make_column("ip_address", &Camera::ipAddress),
            make_column("status", &Camera::status)
        ),
        make_table("registered_events",
            make_column("id", &RegisteredEvent::id, primary_key().autoincrement()),
            make_column("camera_id", &RegisteredEvent::cameraId),
            make_column("event_type", &RegisteredEvent::eventType),
            make_column("severity", &RegisteredEvent::severity),
            make_column("event_time", &RegisteredEvent::eventTime),
            make_column("description", &RegisteredEvent::description),
            make_column("status", &RegisteredEvent::status, default_value("Registered")),
            make_column("duration_sec", &RegisteredEvent::durationSec, default_value(0)),
            foreign_key(&RegisteredEvent::cameraId).references(&Camera::id)
        ),
        make_table("event_status_history",
            make_column("id", &EventStatusHistory::id, primary_key().autoincrement()),
            make_column("event_id", &EventStatusHistory::eventId),
            make_column("old_status", &EventStatusHistory::oldStatus),
            make_column("new_status", &EventStatusHistory::newStatus),
            make_column("changed_at", &EventStatusHistory::changedAt),
            make_column("comment", &EventStatusHistory::comment),
            foreign_key(&EventStatusHistory::eventId).references(&RegisteredEvent::id)
        ),
        make_table("camera_journal",
            make_column("id", &CameraJournalEntry::id, primary_key().autoincrement()),
            make_column("camera_id", &CameraJournalEntry::cameraId),
            make_column("event_id", &CameraJournalEntry::eventId),
            make_column("entry_type", &CameraJournalEntry::entryType),
            make_column("message", &CameraJournalEntry::message),
            make_column("created_at", &CameraJournalEntry::createdAt),
            foreign_key(&CameraJournalEntry::cameraId).references(&Camera::id)
        )
    );
}

using Storage = decltype(createStorage(""));
Storage& getStorage();

// Задати файл БД (наприклад ":memory:" для тестів). Викликати ДО першого getStorage().
void setDatabasePath(const std::string& path);

// Виконати дії в одній транзакції SQLite: true -> COMMIT, false або виняток -> ROLLBACK.
// Бізнес-логіка користується цією функцією і не залежить від ORM напряму.
bool runInTransaction(const std::function<bool()>& work);

void initializeDatabase();
void seedDatabase();
