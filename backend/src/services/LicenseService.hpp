#pragma once

#include <optional>
#include <string>
#include <vector>

#include "config/Config.hpp"
#include "database/Database.hpp"
#include "models/Models.hpp"

namespace license_server {

struct LicenseCheckResult {
    bool        granted{false};
    std::string reason;
    std::string license_type;
};

struct TokenConsumeRequest {
    int64_t     license_id{0};
    int64_t     user_id{0};
    int64_t     amount{1};
    std::string reason;
};

struct FloatingCheckoutRequest {
    int64_t license_id{0};
    int64_t user_id{0};
    int32_t ttl_seconds{3600};
};

class LicenseService {
public:
    LicenseService(Database& db, const FreeQuotaConfig& fq_cfg);

    LicenseObject create_license(const std::string& name,
                                 LicenseType type,
                                 const std::vector<int64_t>& app_ids);

    bool          attach_subscription(int64_t license_id,
                                      const Subscription& sub);
    bool          attach_token_pool(int64_t license_id,
                                    int64_t initial_balance);
    bool          attach_free_quota(int64_t license_id,
                                    int64_t amount,
                                    ResetPeriod reset_period);

    LicenseAssignment            assign(int64_t license_id,
                                        OwnerType owner_type,
                                        int64_t owner_id,
                                        std::optional<Timestamp> start_date = std::nullopt,
                                        std::optional<Timestamp> end_date   = std::nullopt,
                                        std::optional<Timestamp> renew_date = std::nullopt);
    bool                         unassign(int64_t assignment_id);
    std::vector<LicenseAssignment> list_assignments(int64_t license_id);

    std::optional<FullLicense>  find_full_license(int64_t id);
    std::vector<FullLicense>    list_all();
    std::vector<FullLicense>    list_for_owner(OwnerType owner_type, int64_t owner_id);
    std::vector<FullLicense>    list_for_app(int64_t app_id);
    bool                        deactivate(int64_t license_id);
    bool                        remove(int64_t license_id);

    LicenseCheckResult check_access(int64_t app_id,
                                    int64_t user_id,
                                    const std::vector<int64_t>& user_group_ids);

    bool               has_active_assignment(int64_t license_id,
                                             int64_t user_id,
                                             const std::vector<int64_t>& group_ids);

    bool               consume_tokens(const TokenConsumeRequest& req);
    LicenseCheckResult floating_checkout(const FloatingCheckoutRequest& req);
    bool               floating_checkin(int64_t license_id, int64_t user_id);
    void               expire_floating_checkouts();

private:
    Database&          db_;
    FreeQuotaConfig    fq_cfg_;

    bool check_subscription(const LicenseObject& lic,
                             const LicenseAssignment& assignment,
                             LicenseCheckResult& out);
    bool check_perpetual(const LicenseObject& lic,
                         const LicenseAssignment& assignment,
                         LicenseCheckResult& out);
    bool check_tokens(const LicenseObject& lic, int64_t user_id,
                      LicenseCheckResult& out);
    bool check_free_quota(const LicenseObject& lic, int64_t user_id,
                          LicenseCheckResult& out);
    void reset_quota_if_needed(int64_t license_id, int64_t user_id);

    std::vector<int64_t> app_ids_for_license(int64_t license_id);
    template<typename Row>
    LicenseObject        row_to_license(const Row& row);
    template<typename Row>
    LicenseAssignment    row_to_assignment(const Row& row);
};

}
