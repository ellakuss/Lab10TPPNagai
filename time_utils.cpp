#include "time_utils.hpp"
#include <charconv>
#include <chrono>
#include <cstdio>
#include <string_view>

namespace {
    bool parseNumber(std::string_view s, int& out) {
        const char* first = s.data();
        const char* last = s.data() + s.size();
        auto [ptr, ec] = std::from_chars(first, last, out);
        return ec == std::errc{} && ptr == last;
    }
}

std::optional<long long> parseTimestamp(const std::string& text) {
    if (text.size() != 19 || text[4] != '-' || text[7] != '-' ||
        text[10] != ' ' || text[13] != ':' || text[16] != ':')
        return std::nullopt;

    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
    const std::string_view v(text);
    if (!parseNumber(v.substr(0, 4), y) || !parseNumber(v.substr(5, 2), mo) ||
        !parseNumber(v.substr(8, 2), d) || !parseNumber(v.substr(11, 2), h) ||
        !parseNumber(v.substr(14, 2), mi) || !parseNumber(v.substr(17, 2), s))
        return std::nullopt;
    if (h > 23 || mi > 59 || s > 59) return std::nullopt;

    using namespace std::chrono;
    const year_month_day ymd{ year{y}, month{static_cast<unsigned>(mo)},
                              day{static_cast<unsigned>(d)} };
    if (!ymd.ok()) return std::nullopt;

    const long long days = sys_days{ymd}.time_since_epoch().count();
    return days * 86400LL + h * 3600LL + mi * 60LL + s;
}

std::optional<double> minutesBetween(const std::string& from, const std::string& to) {
    const auto a = parseTimestamp(from);
    const auto b = parseTimestamp(to);
    if (!a || !b) return std::nullopt;
    return static_cast<double>(*b - *a) / 60.0;
}

std::string currentTimestamp() {
    using namespace std::chrono;
    const auto now = floor<seconds>(system_clock::now());
    const auto day = floor<days>(now);
    const year_month_day ymd{day};
    const hh_mm_ss<seconds> hms{now - day};
    char buf[32];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02u %02d:%02d:%02d",
                  static_cast<int>(ymd.year()),
                  static_cast<unsigned>(ymd.month()),
                  static_cast<unsigned>(ymd.day()),
                  static_cast<int>(hms.hours().count()),
                  static_cast<int>(hms.minutes().count()),
                  static_cast<int>(hms.seconds().count()));
    return buf;
}
