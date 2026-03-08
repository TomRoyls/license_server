#include "SessionManager.hpp"

#include <algorithm>
#include <stdexcept>

#include "database/schema/Tables.hpp"
#include "utils/TimeUtils.hpp"
#include "utils/UuidUtils.hpp"

namespace license_server {

SessionManager::SessionManager(Database& db, std::chrono::seconds session_ttl)
    : db_(db), session_ttl_(session_ttl) {}

std::string SessionManager::create(const SessionData& data) {
    std::lock_guard lock(mu_);
    persist(data);
    cache_[data.session_id] = data;
    return data.session_id;
}

std::optional<SessionData> SessionManager::get(const std::string& session_id) {
    std::lock_guard lock(mu_);
    auto it = cache_.find(session_id);
    if (it != cache_.end()) {
        if (it->second.expires_at < std::chrono::system_clock::now()) {
            cache_.erase(it);
            return std::nullopt;
        }
        return it->second;
    }
    load_from_db(session_id);
    it = cache_.find(session_id);
    if (it == cache_.end()) return std::nullopt;
    if (it->second.expires_at < std::chrono::system_clock::now()) {
        cache_.erase(it);
        return std::nullopt;
    }
    return it->second;
}

void SessionManager::remove(const std::string& session_id) {
    std::lock_guard lock(mu_);
    cache_.erase(session_id);
    db_.execute([&](auto& conn) {
        db::WebSessions ws;
        conn(sqlpp::delete_from(ws).where(ws.id == session_id));
    });
}

void SessionManager::purge_expired() {
    std::lock_guard lock(mu_);
    auto now_tp = std::chrono::system_clock::now();
    for (auto it = cache_.begin(); it != cache_.end(); ) {
        if (it->second.expires_at < now_tp) it = cache_.erase(it);
        else ++it;
    }
    db_.execute([&](auto& conn) {
        db::WebSessions ws;
        conn(sqlpp::delete_from(ws).where(ws.expiresAt < now_tp));
    });
}

void SessionManager::persist(const SessionData& data) {
    db_.execute([&](auto& conn) {
        db::WebSessions ws;
        conn(sqlpp::insert_into(ws).set(
            ws.id           = data.session_id,
            ws.userId       = data.user_id,
            ws.accessToken  = data.access_token,
            ws.refreshToken = data.refresh_token,
            ws.expiresAt    = data.expires_at,
            ws.createdAt    = std::chrono::system_clock::now()
        ));
    });
}

void SessionManager::load_from_db(const std::string& session_id) {
    db_.execute([&](auto& conn) {
        db::WebSessions ws;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(ws))
            .from(ws)
            .where(ws.id == session_id))) {
            SessionData d;
            d.session_id    = std::string(row.id);
            d.user_id       = row.userId;
            d.access_token  = std::string(row.accessToken);
            d.refresh_token = row.refreshToken.has_value()
                                ? std::string(*row.refreshToken) : "";
            d.expires_at    = row.expiresAt;
            cache_[session_id] = d;
        }
    });
}

}
