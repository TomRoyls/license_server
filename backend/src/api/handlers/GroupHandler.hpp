#pragma once

#include <cstdint>
#include <iostream>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "services/GroupService.hpp"
#include "services/LicenseService.hpp"
#include "config/Config.hpp"

namespace license_server {

inline nlohmann::json group_to_json(const Group& g) {
    return {{"id", g.id}, {"external_id", g.external_id}, {"name", g.name}};
}

class GroupHandler {
public:
    GroupHandler(GroupService& groups, LicenseService& licenses, const OAuthConfig& cfg)
        : groups_(groups), licenses_(licenses), cfg_(cfg) {}

    crow::response list(const crow::request&, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto all = groups_.list_all();
        nlohmann::json arr = nlohmann::json::array();
        for (auto& g : all) arr.push_back(group_to_json(g));
        return json_ok(arr);
    }

    crow::response create(const crow::request& req, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");
        auto g = groups_.create(body.value("external_id", ""), body.value("name", ""));
        return json_created(group_to_json(g));
    }

    crow::response get(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto g = groups_.find_by_id(id);
        if (!g) return not_found();
        return json_ok(group_to_json(*g));
    }

    crow::response members(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto ms = groups_.members(id);
        nlohmann::json arr = nlohmann::json::array();
        for (auto& u : ms) arr.push_back({
            {"id",          u.id},
            {"external_id", u.external_id},
            {"email",       u.email ? nlohmann::json(*u.email) : nlohmann::json(nullptr)},
            {"name",        u.display_name ? nlohmann::json(*u.display_name) : nlohmann::json(nullptr)},
        });
        return json_ok(arr);
    }

    crow::response assign_license(const crow::request& req,
                                   const AuthMiddleware::context& ctx,
                                   int64_t group_id) {
        auto g = groups_.find_by_id(group_id);
        if (!g) return not_found();

        bool is_admin = ctx.auth.is_admin ||
                        groups_.is_group_admin(ctx.auth.groups, g->external_id,
                                               cfg_.group_admin_suffix);
        if (!is_admin) return forbidden();

        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded() || !body.contains("license_id"))
            return bad_request("Missing license_id");
        if (!body["license_id"].is_number_integer())
            return bad_request("license_id must be an integer");

        int64_t license_id = body["license_id"].get<int64_t>();
        auto fl = licenses_.find_full_license(license_id);
        if (!fl) return not_found("License not found");

        try {
            licenses_.assign(license_id, OwnerType::Group, group_id);
        } catch (const std::exception& e) {
            std::cerr << "[groups] License assignment failed: " << e.what() << "\n";
            const std::string msg = e.what();
            if (msg.find("UNIQUE") != std::string::npos
                    || msg.find("Duplicate entry") != std::string::npos) {
                crow::response res(409);
                res.set_header("Content-Type", "application/json");
                res.body = nlohmann::json{{"error", "Assignment failed (possibly duplicate)"}}.dump();
                return res;
            }
            if (msg.find("FOREIGN KEY") != std::string::npos
                    || msg.find("foreign key constraint") != std::string::npos)
                return bad_request("Referenced license or group does not exist");
            throw;
        }
        return json_ok({{"message", "License assigned to group"}});
    }

    crow::response remove(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        if (!groups_.remove(id)) return not_found();
        return crow::response(204);
    }

private:
    GroupService&   groups_;
    LicenseService& licenses_;
    const OAuthConfig& cfg_;
};

}
