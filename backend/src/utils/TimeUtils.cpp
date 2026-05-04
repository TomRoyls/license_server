#include "TimeUtils.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace license_server {

Timestamp now() {
    return std::chrono::system_clock::now();
}

Timestamp from_iso8601(const std::string& s) {
    std::tm tm{};
    std::istringstream ss(s);
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
    if (ss.fail())
        throw std::runtime_error("Invalid ISO 8601 timestamp: " + s);
    auto tp = std::chrono::system_clock::from_time_t(timegm(&tm));
    return tp;
}

std::string to_iso8601(const Timestamp& tp) {
    auto t = std::chrono::system_clock::to_time_t(tp);
    std::tm tm{};
    gmtime_r(&t, &tm);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

bool is_expired(const Timestamp& tp) {
    return tp < std::chrono::system_clock::now();
}

}
