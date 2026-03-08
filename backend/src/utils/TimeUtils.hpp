#pragma once

#include <chrono>
#include <string>

namespace license_server {

using Timestamp = std::chrono::system_clock::time_point;

Timestamp   now();
Timestamp   from_iso8601(const std::string& s);
std::string to_iso8601(const Timestamp& tp);
bool        is_expired(const Timestamp& tp);

inline Timestamp   parse_timestamp(const std::string& s)  { return from_iso8601(s); }
inline std::string format_timestamp(const Timestamp& tp)  { return to_iso8601(tp); }

}
