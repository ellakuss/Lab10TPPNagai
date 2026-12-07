#pragma once
#include "models.hpp"
#include <vector>

// Repository журналу камери (використовується спостерігачем CameraJournalObserver)
class CameraJournalRepository {
public:
    int add(const CameraJournalEntry&);
    std::vector<CameraJournalEntry> getByCamera(int cameraId);
    int countAll();
};
