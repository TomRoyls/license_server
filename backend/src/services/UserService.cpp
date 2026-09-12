#include "UserService.hpp"

#include <algorithm>
#include <stdexcept>

#include "database/schema/Tables.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

UserService::UserService(Database& db) : db_(db) {}

User UserService::upsert_from_claims(const JwtClaims& claims) {
    auto existing = find_by_external_id(claims.sub);
    auto now_tp = std::chrono::system_clock::now();

    if (existing) {
        db_.execute([&](auto& conn) {
            db::Users u;
            conn(sqlpp::update(u).set(
                u.email       = claims.email,
                u.displayName = claims.name,
                u.lastSeenAt  = now_tp
            ).where(u.externalId == claims.sub));
        });
        sync_groups(existing->id, claims.groups);
        existing->email        = claims.email;
        existing->display_name = claims.name;
        existing->groups       = claims.groups;
        return *existing;
    }

    int64_t new_id = 0;
    try {
        db_.execute([&](auto& conn) {
            db::Users u;
            auto result = conn(sqlpp::insert_into(u).set(
                u.externalId  = claims.sub,
                u.email       = claims.email,
                u.displayName = claims.name,
                u.lastSeenAt  = now_tp
            ));
            new_id = static_cast<int64_t>(result.last_insert_id);
        });
    } catch (const std::exception&) {
        // Lost a race with a concurrent first request (UNIQUE violation) —
        // return the row the winner created instead of propagating the error.
        auto winner = find_by_external_id(claims.sub);
        if (winner) {
            sync_groups(winner->id, claims.groups);
            winner->groups = claims.groups;
            return *winner;
        }
        throw;
    }
    sync_groups(new_id, claims.groups);

    User user;
    user.id           = new_id;
    user.external_id  = claims.sub;
    user.email        = claims.email;
    user.display_name = claims.name;
    user.groups       = claims.groups;
    user.last_seen_at = std::chrono::system_clock::now();
    return user;
}

namespace {
User row_to_user(const auto& row) {
    User user;
    user.id           = row.id;
    user.external_id  = std::string(row.externalId);
    user.email        = row.email.has_value()       ? std::make_optional(std::string(*row.email))       : std::nullopt;
    user.display_name = row.displayName.has_value() ? std::make_optional(std::string(*row.displayName)) : std::nullopt;
    user.last_seen_at = row.lastSeenAt;
    return user;
}
}

std::optional<User> UserService::find_by_id(int64_t id) {
    std::optional<User> result;
    db_.execute([&](auto& conn) {
        db::Users u;
        for (const auto& row : conn(sqlpp::select(sqlpp::all_of(u)).from(u).where(u.id == id)))
            result = row_to_user(row);
    });
    if (result) {
        db_.execute([&](auto& conn) {
            db::GroupMembers gm;
            db::Groups grp;
            for (const auto& row : conn(
                sqlpp::select(grp.externalId)
                .from(gm.join(grp).on(gm.groupId == grp.id))
                .where(gm.userId == result->id)))
                result->groups.push_back(std::string(row.externalId));
        });
    }
    return result;
}

std::optional<User> UserService::find_by_external_id(const std::string& external_id) {
    std::optional<User> result;
    db_.execute([&](auto& conn) {
        db::Users u;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(u)).from(u).where(u.externalId == external_id)))
            result = row_to_user(row);
    });
    return result;
}

std::vector<User> UserService::list_all() {
    std::vector<User> results;
    db_.execute([&](auto& conn) {
        db::Users u;
        for (const auto& row : conn(sqlpp::select(sqlpp::all_of(u)).from(u)))
            results.push_back(row_to_user(row));
    });
    return results;
}

bool UserService::is_global_admin(const User& user, const std::string& admin_group) const {
    return std::find(user.groups.begin(), user.groups.end(), admin_group) != user.groups.end();
}

void UserService::sync_groups(int64_t user_id, const std::vector<std::string>& groups) {
    std::unordered_map<std::string, int64_t> group_map;

    // Query all existing groups in a single pass
    db_.execute([&](auto& conn) {
        db::Groups grp;
        for (const auto& row : conn(sqlpp::select(grp.id, grp.externalId).from(grp)))
            group_map[std::string(row.externalId)] = row.id;
    });

    // Insert missing groups
    for (const auto& g : groups) {
        if (group_map.find(g) == group_map.end()) {
            db_.execute([&](auto& conn) {
                db::Groups grp;
                auto res = conn(sqlpp::insert_into(grp).set(
                    grp.externalId = g,
                    grp.name       = g
                ));
                group_map[g] = static_cast<int64_t>(res.last_insert_id);
            });
        }
    }

    // Delete old group memberships and insert new ones
    db_.execute([&](auto& conn) {
        db::GroupMembers gm;
        conn(sqlpp::delete_from(gm).where(gm.userId == user_id));

        for (const auto& g : groups) {
            conn(sqlpp::insert_into(gm).set(
                gm.userId  = user_id,
                gm.groupId = group_map[g]
            ));
        }
    });
}

}
