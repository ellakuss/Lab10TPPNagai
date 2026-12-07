#include "camera_journal_repository.hpp"
#include "database.hpp"

int CameraJournalRepository::add(const CameraJournalEntry& e) {
    return static_cast<int>(getStorage().insert(e));
}

std::vector<CameraJournalEntry> CameraJournalRepository::getByCamera(int cameraId) {
    return getStorage().get_all<CameraJournalEntry>(
        sqlite_orm::where(sqlite_orm::c(&CameraJournalEntry::cameraId) == cameraId),
        sqlite_orm::order_by(&CameraJournalEntry::id));
}

int CameraJournalRepository::countAll() {
    return static_cast<int>(getStorage().count<CameraJournalEntry>());
}
