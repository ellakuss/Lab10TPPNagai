#pragma once
#include <optional>
#include <string>

// Формат часу в БД: "YYYY-MM-DD HH:MM:SS"
std::optional<long long> parseTimestamp(const std::string& text);   // секунди від епохи
std::optional<double> minutesBetween(const std::string& from, const std::string& to);
std::string currentTimestamp();                                     // поточний час (UTC)
