#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace license_server {

using Timestamp = std::chrono::system_clock::time_point;

struct App {
    int64_t     id{0};
    std::string slug;
    std::string name;
    std::optional<std::string> description;
    Timestamp   created_at;
};

enum class LicenseType { Subscription, Perpetual, Addon, Token, FreeQuota };
enum class OwnerType   { User, Group };
enum class ResetPeriod { Never, Monthly, Yearly };

inline std::string to_string(LicenseType t) {
    switch (t) {
        case LicenseType::Subscription: return "subscription";
        case LicenseType::Perpetual:    return "perpetual";
        case LicenseType::Addon:        return "addon";
        case LicenseType::Token:        return "token";
        case LicenseType::FreeQuota:    return "free_quota";
    }
    return "subscription";
}

inline LicenseType license_type_from_string(const std::string& s) {
    if (s == "perpetual")   return LicenseType::Perpetual;
    if (s == "addon")       return LicenseType::Addon;
    if (s == "token")       return LicenseType::Token;
    if (s == "free_quota")  return LicenseType::FreeQuota;
    return LicenseType::Subscription;
}

inline std::string to_string(OwnerType t) {
    return t == OwnerType::User ? "user" : "group";
}

inline OwnerType owner_type_from_string(const std::string& s) {
    return s == "group" ? OwnerType::Group : OwnerType::User;
}

inline std::string to_string(ResetPeriod p) {
    switch (p) {
        case ResetPeriod::Never:   return "never";
        case ResetPeriod::Monthly: return "monthly";
        case ResetPeriod::Yearly:  return "yearly";
    }
    return "never";
}

inline ResetPeriod reset_period_from_string(const std::string& s) {
    if (s == "monthly") return ResetPeriod::Monthly;
    if (s == "yearly")  return ResetPeriod::Yearly;
    return ResetPeriod::Never;
}

struct LicenseObject {
    int64_t     id{0};
    std::string name;
    LicenseType license_type{LicenseType::Subscription};
    bool        is_active{true};
    Timestamp   created_at;
    std::vector<int64_t> app_ids;
};

struct LicenseAssignment {
    int64_t     id{0};
    int64_t     license_id{0};
    OwnerType   owner_type{OwnerType::User};
    int64_t     owner_id{0};
    Timestamp   assigned_at;
};

struct Subscription {
    int64_t              license_id{0};
    Timestamp            start_date;
    std::optional<Timestamp> end_date;
    std::optional<Timestamp> renew_date;
    int32_t              seats{1};
    bool                 is_floating{false};
};

struct TokenPool {
    int64_t license_id{0};
    int64_t initial_balance{0};
    int64_t current_balance{0};
};

struct TokenTransaction {
    int64_t     id{0};
    int64_t     license_id{0};
    int64_t     user_id{0};
    int64_t     amount{0};
    std::optional<std::string> reason;
    Timestamp   created_at;
};

struct FreeQuotaLicense {
    int64_t     license_id{0};
    int64_t     amount{0};
    ResetPeriod reset_period{ResetPeriod::Never};
};

struct FreeQuotaUsage {
    int64_t     id{0};
    int64_t     user_id{0};
    int64_t     license_id{0};
    int64_t     used_amount{0};
    Timestamp   period_start;
    std::optional<Timestamp> reset_at;
};

struct FloatingCheckout {
    int64_t   id{0};
    int64_t   license_id{0};
    int64_t   user_id{0};
    Timestamp checked_out_at;
    Timestamp expires_at;
};

struct User {
    int64_t     id{0};
    std::string external_id;
    std::optional<std::string> email;
    std::optional<std::string> display_name;
    Timestamp   last_seen_at;
    std::vector<std::string> groups;
};

struct Group {
    int64_t     id{0};
    std::string external_id;
    std::string name;
};

struct WebSession {
    std::string id;
    int64_t     user_id{0};
    std::string access_token;
    std::optional<std::string> refresh_token;
    Timestamp   expires_at;
    Timestamp   created_at;
};

struct FullLicense {
    LicenseObject object;
    std::optional<Subscription>    subscription;
    std::optional<TokenPool>       token_pool;
    std::optional<FreeQuotaLicense> free_quota;
    std::vector<LicenseAssignment> assignments;
};

}
