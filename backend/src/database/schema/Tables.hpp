#pragma once

#include <optional>
#include <sqlpp23/core/basic/table.h>
#include <sqlpp23/core/basic/table_columns.h>
#include <sqlpp23/core/name/create_name_tag.h>
#include <sqlpp23/core/type_traits.h>

namespace db {

struct Apps_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct Slug {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(slug, slug);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct Name {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(name, name);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct Description {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(description, description);
        using data_type  = std::optional<::sqlpp::text>;
        using has_default = std::true_type;
    };
    struct CreatedAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(created_at, createdAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(apps, apps);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, Slug, Name, Description, CreatedAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<Apps_>, Slug>,
        sqlpp::column_t<sqlpp::table_t<Apps_>, Name>>;
};
using Apps = ::sqlpp::table_t<Apps_>;

struct LicenseObjects_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct Name {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(name, name);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct LicenseType {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_type, licenseType);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct IsActive {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(is_active, isActive);
        using data_type  = ::sqlpp::boolean;
        using has_default = std::true_type;
    };
    struct CreatedAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(created_at, createdAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_objects, licenseObjects);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, Name, LicenseType, IsActive, CreatedAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<LicenseObjects_>, Name>,
        sqlpp::column_t<sqlpp::table_t<LicenseObjects_>, LicenseType>>;
};
using LicenseObjects = ::sqlpp::table_t<LicenseObjects_>;

struct LicenseAssignments_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct OwnerType {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(owner_type, ownerType);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct OwnerId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(owner_id, ownerId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct AssignedAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(assigned_at, assignedAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_assignments, licenseAssignments);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, LicenseId, OwnerType, OwnerId, AssignedAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<LicenseAssignments_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<LicenseAssignments_>, OwnerType>,
        sqlpp::column_t<sqlpp::table_t<LicenseAssignments_>, OwnerId>>;
};
using LicenseAssignments = ::sqlpp::table_t<LicenseAssignments_>;

struct Subscriptions_ {
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct StartDate {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(start_date, startDate);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::false_type;
    };
    struct EndDate {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(end_date, endDate);
        using data_type  = std::optional<::sqlpp::timestamp>;
        using has_default = std::true_type;
    };
    struct RenewDate {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(renew_date, renewDate);
        using data_type  = std::optional<::sqlpp::timestamp>;
        using has_default = std::true_type;
    };
    struct Seats {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(seats, seats);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct IsFloating {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(is_floating, isFloating);
        using data_type  = ::sqlpp::boolean;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(subscriptions, subscriptions);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, LicenseId, StartDate, EndDate, RenewDate, Seats, IsFloating>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<Subscriptions_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<Subscriptions_>, StartDate>>;
};
using Subscriptions = ::sqlpp::table_t<Subscriptions_>;

struct TokenPools_ {
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct InitialBalance {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(initial_balance, initialBalance);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct CurrentBalance {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(current_balance, currentBalance);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(token_pools, tokenPools);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, LicenseId, InitialBalance, CurrentBalance>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<TokenPools_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<TokenPools_>, InitialBalance>,
        sqlpp::column_t<sqlpp::table_t<TokenPools_>, CurrentBalance>>;
};
using TokenPools = ::sqlpp::table_t<TokenPools_>;

struct TokenTransactions_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct UserId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(user_id, userId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct Amount {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(amount, amount);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct Reason {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(reason, reason);
        using data_type  = std::optional<::sqlpp::text>;
        using has_default = std::true_type;
    };
    struct CreatedAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(created_at, createdAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(token_transactions, tokenTransactions);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, LicenseId, UserId, Amount, Reason, CreatedAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<TokenTransactions_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<TokenTransactions_>, UserId>,
        sqlpp::column_t<sqlpp::table_t<TokenTransactions_>, Amount>>;
};
using TokenTransactions = ::sqlpp::table_t<TokenTransactions_>;

struct FreeQuotaConfigs_ {
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct Amount {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(amount, amount);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct ResetPeriod {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(reset_period, resetPeriod);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(free_quota_configs, freeQuotaConfigs);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, LicenseId, Amount, ResetPeriod>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<FreeQuotaConfigs_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<FreeQuotaConfigs_>, Amount>,
        sqlpp::column_t<sqlpp::table_t<FreeQuotaConfigs_>, ResetPeriod>>;
};
using FreeQuotaConfigs = ::sqlpp::table_t<FreeQuotaConfigs_>;

struct FreeQuotaUsage_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct UserId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(user_id, userId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct UsedAmount {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(used_amount, usedAmount);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct PeriodStart {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(period_start, periodStart);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::false_type;
    };
    struct ResetAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(reset_at, resetAt);
        using data_type  = std::optional<::sqlpp::timestamp>;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(free_quota_usage, freeQuotaUsage);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, UserId, LicenseId, UsedAmount, PeriodStart, ResetAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<FreeQuotaUsage_>, UserId>,
        sqlpp::column_t<sqlpp::table_t<FreeQuotaUsage_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<FreeQuotaUsage_>, PeriodStart>>;
};
using FreeQuotaUsage = ::sqlpp::table_t<FreeQuotaUsage_>;

struct LicenseAppLinks_ {
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct AppId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(app_id, appId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_app_links, licenseAppLinks);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, LicenseId, AppId>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<LicenseAppLinks_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<LicenseAppLinks_>, AppId>>;
};
using LicenseAppLinks = ::sqlpp::table_t<LicenseAppLinks_>;

struct FloatingCheckouts_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct LicenseId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(license_id, licenseId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct UserId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(user_id, userId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct CheckedOutAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(checked_out_at, checkedOutAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    struct ExpiresAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(expires_at, expiresAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(floating_checkouts, floatingCheckouts);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, LicenseId, UserId, CheckedOutAt, ExpiresAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<FloatingCheckouts_>, LicenseId>,
        sqlpp::column_t<sqlpp::table_t<FloatingCheckouts_>, UserId>,
        sqlpp::column_t<sqlpp::table_t<FloatingCheckouts_>, ExpiresAt>>;
};
using FloatingCheckouts = ::sqlpp::table_t<FloatingCheckouts_>;

struct Users_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct ExternalId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(external_id, externalId);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct Email {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(email, email);
        using data_type  = std::optional<::sqlpp::text>;
        using has_default = std::true_type;
    };
    struct DisplayName {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(display_name, displayName);
        using data_type  = std::optional<::sqlpp::text>;
        using has_default = std::true_type;
    };
    struct LastSeenAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(last_seen_at, lastSeenAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(users, users);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, ExternalId, Email, DisplayName, LastSeenAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<Users_>, ExternalId>>;
};
using Users = ::sqlpp::table_t<Users_>;

struct Groups_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::integral;
        using has_default = std::true_type;
    };
    struct ExternalId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(external_id, externalId);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct Name {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(name, name);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(groups, groups);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, ExternalId, Name>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<Groups_>, ExternalId>,
        sqlpp::column_t<sqlpp::table_t<Groups_>, Name>>;
};
using Groups = ::sqlpp::table_t<Groups_>;

struct GroupMembers_ {
    struct GroupId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(group_id, groupId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct UserId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(user_id, userId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(group_members, groupMembers);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, GroupId, UserId>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<GroupMembers_>, GroupId>,
        sqlpp::column_t<sqlpp::table_t<GroupMembers_>, UserId>>;
};
using GroupMembers = ::sqlpp::table_t<GroupMembers_>;

struct WebSessions_ {
    struct Id {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(id, id);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct UserId {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(user_id, userId);
        using data_type  = ::sqlpp::integral;
        using has_default = std::false_type;
    };
    struct AccessToken {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(access_token, accessToken);
        using data_type  = ::sqlpp::text;
        using has_default = std::false_type;
    };
    struct RefreshToken {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(refresh_token, refreshToken);
        using data_type  = std::optional<::sqlpp::text>;
        using has_default = std::true_type;
    };
    struct ExpiresAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(expires_at, expiresAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::false_type;
    };
    struct CreatedAt {
        SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(created_at, createdAt);
        using data_type  = ::sqlpp::timestamp;
        using has_default = std::true_type;
    };
    SQLPP_CREATE_NAME_TAG_FOR_SQL_AND_CPP(web_sessions, webSessions);
    template<typename T>
    using _table_columns = sqlpp::table_columns<T, Id, UserId, AccessToken, RefreshToken, ExpiresAt, CreatedAt>;
    using _required_insert_columns = sqlpp::detail::type_set<
        sqlpp::column_t<sqlpp::table_t<WebSessions_>, Id>,
        sqlpp::column_t<sqlpp::table_t<WebSessions_>, UserId>,
        sqlpp::column_t<sqlpp::table_t<WebSessions_>, AccessToken>,
        sqlpp::column_t<sqlpp::table_t<WebSessions_>, ExpiresAt>>;
};
using WebSessions = ::sqlpp::table_t<WebSessions_>;

}
