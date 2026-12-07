#include "database.hpp"
#include <vector>

namespace {
    std::string& databasePath() {
        static std::string path = "surveillance.db";
        return path;
    }
}

void setDatabasePath(const std::string& path) { databasePath() = path; }

Storage& getStorage() {
    static Storage s = createStorage(databasePath());
    return s;
}

bool runInTransaction(const std::function<bool()>& work) {
    return getStorage().transaction(work);
}

void initializeDatabase() {
    auto& s = getStorage();
    s.open_forever();        // одне з'єднання на весь час роботи програми
    s.sync_schema();         // створення таблиць; перевірка FK вмикається автоматично,
    // бо в схемі є foreign_key(...)
}

void seedDatabase() {
    auto& s = getStorage();

    s.transaction([&] {
        s.remove_all<EventStatusHistory>();   // спочатку найбільш залежні таблиці
        s.remove_all<CameraJournalEntry>();
        s.remove_all<RegisteredEvent>();
        s.remove_all<Camera>();

        const std::vector<Camera> cams = {
            { 0, "Entrance camera",  "Main entrance",   "192.168.1.101", "active" },
            { 0, "Parking camera",   "Parking area",    "192.168.1.102", "active" },
            { 0, "Warehouse camera", "Warehouse",       "192.168.1.103", "active" },
            { 0, "Office camera",    "Office floor",    "192.168.1.104", "active" },
            { 0, "Perimeter camera", "North perimeter", "192.168.1.105", "maintenance" }
        };

        std::vector<int> id;                       // реальні id камер
        for (const auto& c : cams)
            id.push_back(static_cast<int>(s.insert(c)));

        // у кожній події: індекс камери (0..4), тип, важливість, час, опис, тривалість (с)
        struct Ev { int cam; const char* type; int sev; const char* time; const char* desc; int dur; };
        const std::vector<Ev> ev = {
            { 0, "motion",    2, "2026-11-17 08:10:00", "Movement near entrance",       20 },
            { 0, "person",    3, "2026-11-17 08:15:00", "Person detected",              45 },
            { 0, "intrusion", 5, "2026-11-17 08:20:00", "Restricted zone entry",       180 },
            { 1, "vehicle",   2, "2026-11-17 09:00:00", "Vehicle entered parking",     60 },
            { 1, "motion",    1, "2026-11-17 09:05:00", "Movement in parking",         15 },
            { 1, "person",    3, "2026-11-17 09:10:00", "Person near cars",            90 },
            { 2, "motion",    2, "2026-11-17 10:00:00", "Movement in warehouse",       30 },
            { 2, "intrusion", 4, "2026-11-17 10:15:00", "Unexpected warehouse access", 240 },
            { 2, "person",    2, "2026-11-17 10:20:00", "Worker detected",             60 },
            { 3, "person",    1, "2026-11-17 11:00:00", "Employee entered office",     45 },
            { 3, "motion",    1, "2026-11-17 11:30:00", "Movement in office",          20 },
            { 3, "object",    2, "2026-11-17 12:00:00", "Object in corridor",          35 },
            { 4, "motion",    2, "2026-11-17 12:30:00", "Perimeter movement",          50 },
            { 4, "intrusion", 5, "2026-11-17 12:45:00", "Perimeter breach",           420 },
            { 4, "vehicle",   3, "2026-11-17 13:00:00", "Vehicle near perimeter",     120 }
        };

        for (const auto& e : ev)
            s.insert(RegisteredEvent{ 0, id[e.cam], e.type, e.sev, e.time, e.desc,
                                      "Registered", e.dur });

        return true;
        });
}
