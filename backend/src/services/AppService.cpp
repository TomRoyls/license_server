#include "AppService.hpp"

#include <stdexcept>

#include "database/schema/Tables.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

AppService::AppService(Database& db) : db_(db) {}

template<typename Row>
App AppService::row_to_app(const Row& row) const {
    App a;
    a.id          = row.id;
    a.slug        = std::string(row.slug);
    a.name        = std::string(row.name);
    a.description = row.description.has_value()
                    ? std::make_optional(std::string(*row.description))
                    : std::nullopt;
    a.created_at  = row.createdAt;
    return a;
}

App AppService::create(const std::string& slug, const std::string& name,
                       const std::optional<std::string>& description) {
    int64_t new_id = 0;
    db_.execute([&](auto& conn) {
        db::Apps a;
        auto now_tp = std::chrono::system_clock::now();
        if (description) {
            auto res = conn(sqlpp::insert_into(a).set(
                a.slug        = slug,
                a.name        = name,
                a.description = *description,
                a.createdAt   = now_tp
            ));
            new_id = static_cast<int64_t>(res.last_insert_id);
        } else {
            auto res = conn(sqlpp::insert_into(a).set(
                a.slug      = slug,
                a.name      = name,
                a.createdAt = now_tp
            ));
            new_id = static_cast<int64_t>(res.last_insert_id);
        }
    });
    App app;
    app.id          = new_id;
    app.slug        = slug;
    app.name        = name;
    app.description = description;
    app.created_at  = std::chrono::system_clock::now();
    return app;
}

std::optional<App> AppService::find_by_id(int64_t id) {
    std::optional<App> result;
    db_.execute([&](auto& conn) {
        db::Apps a;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(a)).from(a).where(a.id == id)))
            result = row_to_app(row);
    });
    return result;
}

std::optional<App> AppService::find_by_slug(const std::string& slug) {
    std::optional<App> result;
    db_.execute([&](auto& conn) {
        db::Apps a;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(a)).from(a).where(a.slug == slug)))
            result = row_to_app(row);
    });
    return result;
}

std::vector<App> AppService::list_all() {
    std::vector<App> results;
    db_.execute([&](auto& conn) {
        db::Apps a;
        for (const auto& row : conn(sqlpp::select(sqlpp::all_of(a)).from(a)))
            results.push_back(row_to_app(row));
    });
    return results;
}

bool AppService::update(int64_t id, const std::string& name,
                        const std::optional<std::string>& description) {
    bool updated = false;
    db_.execute([&](auto& conn) {
        db::Apps a;
        auto res = conn(sqlpp::update(a).set(
            a.name        = name,
            a.description = description.value_or("")
        ).where(a.id == id));
        updated = (res.affected_rows > 0);
    });
    return updated;
}

bool AppService::remove(int64_t id) {
    bool removed = false;
    db_.execute([&](auto& conn) {
        db::Apps a;
        auto res = conn(sqlpp::delete_from(a).where(a.id == id));
        removed = (res.affected_rows > 0);
    });
    return removed;
}

}
