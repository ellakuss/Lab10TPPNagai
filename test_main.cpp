#include "database.hpp"
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    setDatabasePath(":memory:");      // тести не торкаються файлу surveillance.db
    initializeDatabase();
    return RUN_ALL_TESTS();
}
