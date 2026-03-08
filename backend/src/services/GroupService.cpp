#include "GroupService.hpp"

#include <algorithm>

#include "database/schema/Tables.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

GroupService::GroupService(Database& db) : db_(db) {}

Group GroupService::create(const std::string& external_id, const std::string& name) {
    int64_t new_id = 0;
    db_.execute([&](auto& conn) {
        db::Groups g;
        auto res = conn(sqlpp::insert_into(g).set(
            g.externalId = external_id,
            g.name       = name
        ));
        new_id = static_cast<int64_t>(res.last_insert_id);
    });
    return Group{.id = new_id, .external_id = external_id, .name = name};
}

std::optional<Group> GroupService::find_by_id(int64_t id) {
    std::optional<Group> result;
    db_.execute([&](auto& conn) {
        db::Groups g;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(g)).from(g).where(g.id == id)))
            result = Group{.id = row.id, .external_id = std::string(row.externalId), .name = std::string(row.name)};
    });
    return result;
}

std::optional<Group> GroupService::find_by_external_id(const std::string& external_id) {
    std::optional<Group> result;
    db_.execute([&](auto& conn) {
        db::Groups g;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(g)).from(g).where(g.externalId == external_id)))
            result = Group{.id = row.id, .external_id = std::string(row.externalId), .name = std::string(row.name)};
    });
    return result;
}

std::vector<Group> GroupService::list_all() {
    std::vector<Group> results;
    db_.execute([&](auto& conn) {
        db::Groups g;
        for (const auto& row : conn(sqlpp::select(sqlpp::all_of(g)).from(g)))
            results.push_back(Group{.id = row.id, .external_id = std::string(row.externalId), .name = std::string(row.name)});
    });
    return results;
}

std::vector<User> GroupService::members(int64_t group_id) {
    std::vector<User> results;
    db_.execute([&](auto& conn) {
        db::GroupMembers gm;
        db::Users u;
        for (const auto& row : conn(
            sqlpp::select(u.id, u.externalId, u.email, u.displayName, u.lastSeenAt)
            .from(gm.join(u).on(gm.userId == u.id))
            .where(gm.groupId == group_id))) {
            User user;
            user.id           = row.id;
            user.external_id  = std::string(row.externalId);
            user.email        = row.email.has_value()       ? std::make_optional(std::string(*row.email))       : std::nullopt;
            user.display_name = row.displayName.has_value() ? std::make_optional(std::string(*row.displayName)) : std::nullopt;
            user.last_seen_at = row.lastSeenAt;
            results.push_back(std::move(user));
        }
    });
    return results;
}

bool GroupService::remove(int64_t id) {
    bool removed = false;
    db_.execute([&](auto& conn) {
        db::Groups g;
        auto res = conn(sqlpp::delete_from(g).where(g.id == id));
        removed = (res.affected_rows > 0);
    });
    return removed;
}

bool GroupService::is_group_admin(const std::vector<std::string>& user_groups,
                                   const std::string& group_external_id,
                                   const std::string& admin_suffix) const {
    std::string admin_group = group_external_id + admin_suffix;
    return std::find(user_groups.begin(), user_groups.end(), admin_group) != user_groups.end();
}

}
