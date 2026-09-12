#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>

#include <crow.h>
#include <nlohmann/json.hpp>

#include "api/middleware/AuthMiddleware.hpp"
#include "api/handlers/AppHandler.hpp"
#include "services/AppService.hpp"
#include "services/LicenseService.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

inline nlohmann::json assignment_to_json(const LicenseAssignment& a) {
    return {
        {"id",          a.id},
        {"license_id",  a.license_id},
        {"owner_type",  to_string(a.owner_type)},
        {"owner_id",    a.owner_id},
        {"start_date",  a.start_date  ? nlohmann::json(format_timestamp(*a.start_date))  : nlohmann::json(nullptr)},
        {"end_date",    a.end_date    ? nlohmann::json(format_timestamp(*a.end_date))    : nlohmann::json(nullptr)},
        {"renew_date",  a.renew_date  ? nlohmann::json(format_timestamp(*a.renew_date))  : nlohmann::json(nullptr)},
        {"assigned_at", format_timestamp(a.assigned_at)},
    };
}

inline nlohmann::json license_to_json(const FullLicense& fl, AppService& apps) {
    auto& o = fl.object;
    nlohmann::json assignments = nlohmann::json::array();
    for (const auto& a : fl.assignments)
        assignments.push_back(assignment_to_json(a));

    nlohmann::json apps_json = nlohmann::json::array();
    for (auto app_id : o.app_ids) {
        if (auto app = apps.find_by_id(app_id))
            apps_json.push_back(app_to_json(*app));
    }

    nlohmann::json j = {
        {"id",           o.id},
        {"name",         o.name},
        {"license_type", to_string(o.license_type)},
        {"active",       o.is_active},
        {"created_at",   format_timestamp(o.created_at)},
        {"app_ids",      o.app_ids},
        {"apps",         apps_json},
        {"assignments",  assignments},
    };
    if (fl.subscription) {
        auto& s = *fl.subscription;
        j["subscription"] = {
            {"seats",        s.seats},
            {"is_floating",  s.is_floating},
        };
    }
    if (fl.token_pool) {
        j["token_pool"] = {
            {"initial_balance", fl.token_pool->initial_balance},
            {"current_balance", fl.token_pool->current_balance},
        };
    }
    if (fl.free_quota) {
        j["free_quota"] = {
            {"amount",       fl.free_quota->amount},
            {"reset_period", to_string(fl.free_quota->reset_period)},
        };
    }
    return j;
}

class LicenseHandler {
public:
    LicenseHandler(LicenseService& licenses, AppService& apps)
        : licenses_(licenses), apps_(apps) {}

    crow::response list(const crow::request& req, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto params = crow::query_string(req.url_params);
        nlohmann::json arr = nlohmann::json::array();

        if (params.get("app_id")) {
            std::string app_id_str = params.get("app_id");
            if (app_id_str.empty()
                    || app_id_str.find_first_not_of("0123456789") != std::string::npos)
                return bad_request("app_id must be an integer");
            int64_t app_id = 0;
            try {
                app_id = std::stoll(app_id_str);
            } catch (const std::exception&) {
                return bad_request("app_id must be an integer");
            }
            auto lics = licenses_.list_for_app(app_id);
            for (auto& fl : lics) arr.push_back(license_to_json(fl, apps_));
        } else {
            auto lics = licenses_.list_all();
            for (auto& fl : lics) arr.push_back(license_to_json(fl, apps_));
        }
        return json_ok(arr);
    }

    crow::response create(const crow::request& req, const AuthMiddleware::context& ctx) {
        REQUIRE_AUTH(ctx);
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        if (!body.contains("name") || !body["name"].is_string()
                || body["name"].get<std::string>().empty())
            return bad_request("name must be a non-empty string");
        std::string name = body["name"].get<std::string>();

        std::vector<int64_t> app_ids;
        if (body.contains("app_ids")) {
            if (!body["app_ids"].is_array())
                return bad_request("app_ids must be an array of integers");
            for (const auto& id : body["app_ids"]) {
                if (!id.is_number_integer())
                    return bad_request("app_ids must be an array of integers");
                app_ids.push_back(id.get<int64_t>());
            }
        }

        if (!body.contains("license_type") || !body["license_type"].is_string())
            return bad_request("license_type must be one of: subscription, perpetual, addon, token, free_quota");
        const std::string type_str = body["license_type"].get<std::string>();
        const std::array<std::string_view, 5> valid_types = {
            "subscription", "perpetual", "addon", "token", "free_quota"};
        if (std::find(valid_types.begin(), valid_types.end(), type_str) == valid_types.end())
            return bad_request("license_type must be one of: subscription, perpetual, addon, token, free_quota");
        auto type = license_type_from_string(type_str);

        if ((type == LicenseType::Subscription || type == LicenseType::Perpetual
                || type == LicenseType::Addon) && body.contains("subscription")) {
            auto& sd = body["subscription"];
            if (sd.contains("seats")
                    && (!sd["seats"].is_number_integer() || sd["seats"].get<int64_t>() < 1))
                return bad_request("subscription.seats must be a positive integer");
        }
        if (type == LicenseType::Token && body.contains("initial_balance")
                && (!body["initial_balance"].is_number_integer()
                    || body["initial_balance"].get<int64_t>() < 0))
            return bad_request("initial_balance must be a non-negative integer");
        if (type == LicenseType::FreeQuota && body.contains("amount")
                && (!body["amount"].is_number_integer() || body["amount"].get<int64_t>() < 1))
            return bad_request("amount must be a positive integer");

        auto lic = licenses_.create_license(name, type, app_ids);

        if (type == LicenseType::Subscription || type == LicenseType::Perpetual
                || type == LicenseType::Addon) {
            if (body.contains("subscription")) {
                auto& sd = body["subscription"];
                Subscription sub;
                sub.license_id  = lic.id;
                sub.seats       = sd.value("seats", 1);
                sub.is_floating = sd.value("is_floating", false);
                licenses_.attach_subscription(lic.id, sub);
            }
        } else if (type == LicenseType::Token) {
            int64_t bal = body.value("initial_balance", 0LL);
            licenses_.attach_token_pool(lic.id, bal);
        } else if (type == LicenseType::FreeQuota) {
            int64_t amount = body.value("amount", 0LL);
            auto rp = reset_period_from_string(body.value("reset_period", "never"));
            licenses_.attach_free_quota(lic.id, amount, rp);
        }

        auto full = licenses_.find_full_license(lic.id);
        if (!full) return crow::response(500);
        return json_created(license_to_json(*full, apps_));
    }

    crow::response get(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto fl = licenses_.find_full_license(id);
        if (!fl) return not_found();
        return json_ok(license_to_json(*fl, apps_));
    }

    crow::response deactivate(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.deactivate(id)) return not_found();
        return crow::response(204);
    }

    crow::response remove(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.remove(id)) return not_found();
        return crow::response(204);
    }

    crow::response list_assignments(const crow::request&, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto assignments = licenses_.list_assignments(id);
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& a : assignments)
            arr.push_back(assignment_to_json(a));
        return json_ok(arr);
    }

    crow::response create_assignment(const crow::request& req, const AuthMiddleware::context& ctx, int64_t id) {
        REQUIRE_AUTH(ctx);
        auto body = nlohmann::json::parse(req.body, nullptr, false);
        if (body.is_discarded()) return bad_request("Invalid JSON");

        auto owner_type = owner_type_from_string(body.value("owner_type", "user"));
        int64_t owner_id = body.value("owner_id", 0LL);
        if (owner_id == 0) return bad_request("owner_id is required");

        std::optional<Timestamp> start_date, end_date, renew_date;
        if (body.contains("start_date") && !body["start_date"].is_null()) {
            if (!body["start_date"].is_string())
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            try {
                start_date = parse_timestamp(body["start_date"].get<std::string>());
            } catch (const std::runtime_error&) {
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            }
        }
        if (body.contains("end_date") && !body["end_date"].is_null()) {
            if (!body["end_date"].is_string())
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            try {
                end_date = parse_timestamp(body["end_date"].get<std::string>());
            } catch (const std::runtime_error&) {
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            }
        }
        if (body.contains("renew_date") && !body["renew_date"].is_null()) {
            if (!body["renew_date"].is_string())
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            try {
                renew_date = parse_timestamp(body["renew_date"].get<std::string>());
            } catch (const std::runtime_error&) {
                return bad_request("Invalid timestamp format, expected YYYY-MM-DDTHH:MM:SS");
            }
        }

        try {
            auto a = licenses_.assign(id, owner_type, owner_id, start_date, end_date, renew_date);
            return json_created(assignment_to_json(a));
        } catch (const std::exception& e) {
            std::cerr << "[licenses] Assignment failed: " << e.what() << "\n";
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
                return bad_request("Referenced owner does not exist");
            throw;
        }
    }

    crow::response delete_assignment(const crow::request&, const AuthMiddleware::context& ctx, int64_t, int64_t aid) {
        REQUIRE_AUTH(ctx);
        if (!licenses_.unassign(aid)) return not_found();
        return crow::response(204);
    }

private:
    LicenseService& licenses_;
    AppService&     apps_;
};

}
