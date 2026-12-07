#include "camera_repository.hpp"
#include "database.hpp"
int CameraRepository::add(const Camera& c){return (int)getStorage().insert(c);}
std::optional<Camera> CameraRepository::getById(int id){return getStorage().get_optional<Camera>(id);}
std::vector<Camera> CameraRepository::getAll(){return getStorage().get_all<Camera>(sqlite_orm::order_by(&Camera::id));}
bool CameraRepository::update(const Camera& c){if(!getById(c.id)) return false; getStorage().update(c); return true;}
bool CameraRepository::remove(int id){
 if(!getById(id)) return false;
 auto& s = getStorage();
 // Лаба 10: події мають залежні записи (історія станів), тому видаляємо їх першими
 for (const auto& e : s.get_all<RegisteredEvent>(
          sqlite_orm::where(sqlite_orm::c(&RegisteredEvent::cameraId)==id)))
  s.remove_all<EventStatusHistory>(
      sqlite_orm::where(sqlite_orm::c(&EventStatusHistory::eventId)==e.id));
 s.remove_all<CameraJournalEntry>(
     sqlite_orm::where(sqlite_orm::c(&CameraJournalEntry::cameraId)==id));
 s.remove_all<RegisteredEvent>(sqlite_orm::where(sqlite_orm::c(&RegisteredEvent::cameraId)==id));
 s.remove<Camera>(id); return true;
}
