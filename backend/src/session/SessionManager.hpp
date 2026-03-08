#pragma once

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

#include "database/Database.hpp"
#include "models/Models.hpp"

namespace license_server {

struct SessionData {
    std::string              session_id;
    int64_t                  user_id{0};
    bool                     is_admin{false};
    std::string              access_token;
    std::string              refresh_token;
    std::chrono::system_clock::time_point expires_at;
};

class SessionManager {
public:
    explicit SessionManager(Database& db,
                            std::chrono::seconds session_ttl = std::chrono::hours(8));

    std::string              create(const SessionData& data);
    std::optional<SessionData> get(const std::string& session_id);
    void                     remove(const std::string& session_id);
    void                     purge_expired();

private:
    Database& db_;
    std::chrono::seconds session_ttl_;
    std::unordered_map<std::string, SessionData> cache_;
    std::mutex mu_;

    void persist(const SessionData& data);
    void load_from_db(const std::string& session_id);
};

}
