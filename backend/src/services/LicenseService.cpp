#include "LicenseService.hpp"

#include <chrono>
#include <stdexcept>

#include "database/schema/Tables.hpp"
#include "utils/TimeUtils.hpp"

namespace license_server {

LicenseService::LicenseService(Database& db, const FreeQuotaConfig& fq_cfg)
    : db_(db), fq_cfg_(fq_cfg) {}

template<typename Row>
LicenseObject LicenseService::row_to_license(const Row& row) {
    LicenseObject lic;
    lic.id           = row.id;
    lic.name         = std::string(row.name);
    lic.license_type = license_type_from_string(std::string(row.licenseType));
    lic.is_active    = row.isActive;
    lic.created_at   = row.createdAt;
    return lic;
}

template<typename Row>
LicenseAssignment LicenseService::row_to_assignment(const Row& row) {
    LicenseAssignment a;
    a.id          = row.id;
    a.license_id  = row.licenseId;
    a.owner_type  = owner_type_from_string(std::string(row.ownerType));
    a.owner_id    = row.ownerId;
    a.start_date  = row.startDate.has_value() ? std::make_optional(row.startDate.value()) : std::nullopt;
    a.end_date    = row.endDate.has_value()   ? std::make_optional(row.endDate.value())   : std::nullopt;
    a.renew_date  = row.renewDate.has_value() ? std::make_optional(row.renewDate.value()) : std::nullopt;
    a.assigned_at = row.assignedAt;
    return a;
}

std::vector<int64_t> LicenseService::app_ids_for_license(int64_t license_id) {
    std::vector<int64_t> ids;
    db_.execute([&](auto& conn) {
        db::LicenseAppLinks lal;
        for (const auto& row : conn(
            sqlpp::select(lal.appId).from(lal).where(lal.licenseId == license_id)))
            ids.push_back(row.appId);
    });
    return ids;
}

LicenseObject LicenseService::create_license(const std::string& name,
                                              LicenseType type,
                                              const std::vector<int64_t>& app_ids) {
    int64_t new_id = 0;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        auto res = conn(sqlpp::insert_into(lo).set(
            lo.name        = name,
            lo.licenseType = to_string(type),
            lo.isActive    = true,
            lo.createdAt   = std::chrono::system_clock::now()
        ));
        new_id = static_cast<int64_t>(res.last_insert_id);
    });
    for (auto app_id : app_ids) {
        db_.execute([&](auto& conn) {
            db::LicenseAppLinks lal;
            conn(sqlpp::insert_into(lal).set(
                lal.licenseId = new_id,
                lal.appId     = app_id
            ));
        });
    }
    LicenseObject lic;
    lic.id           = new_id;
    lic.name         = name;
    lic.license_type = type;
    lic.is_active    = true;
    lic.created_at   = std::chrono::system_clock::now();
    lic.app_ids      = app_ids;
    return lic;
}

LicenseAssignment LicenseService::assign(int64_t license_id,
                                          OwnerType owner_type,
                                          int64_t owner_id,
                                          std::optional<Timestamp> start_date,
                                          std::optional<Timestamp> end_date,
                                          std::optional<Timestamp> renew_date) {
    int64_t new_id = 0;
    auto now_tp = std::chrono::system_clock::now();
    db_.execute([&](auto& conn) {
        db::LicenseAssignments la;
        auto res = conn(sqlpp::insert_into(la).set(
            la.licenseId  = license_id,
            la.ownerType  = to_string(owner_type),
            la.ownerId    = owner_id,
            la.startDate  = start_date,
            la.endDate    = end_date,
            la.renewDate  = renew_date,
            la.assignedAt = now_tp
        ));
        new_id = static_cast<int64_t>(res.last_insert_id);
    });
    LicenseAssignment a;
    a.id          = new_id;
    a.license_id  = license_id;
    a.owner_type  = owner_type;
    a.owner_id    = owner_id;
    a.start_date  = start_date;
    a.end_date    = end_date;
    a.renew_date  = renew_date;
    a.assigned_at = now_tp;
    return a;
}

bool LicenseService::unassign(int64_t assignment_id) {
    bool ok = false;
    db_.execute([&](auto& conn) {
        db::LicenseAssignments la;
        auto res = conn(sqlpp::delete_from(la).where(la.id == assignment_id));
        ok = (res.affected_rows > 0);
    });
    return ok;
}

std::vector<LicenseAssignment> LicenseService::list_assignments(int64_t license_id) {
    std::vector<LicenseAssignment> result;
    db_.execute([&](auto& conn) {
        db::LicenseAssignments la;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(la)).from(la).where(la.licenseId == license_id)))
            result.push_back(row_to_assignment(row));
    });
    return result;
}

bool LicenseService::attach_subscription(int64_t license_id, const Subscription& sub) {
    db_.execute([&](auto& conn) {
        db::Subscriptions s;
        conn(sqlpp::insert_into(s).set(
            s.licenseId  = license_id,
            s.seats      = sub.seats,
            s.isFloating = sub.is_floating
        ));
    });
    return true;
}

bool LicenseService::attach_token_pool(int64_t license_id, int64_t initial_balance) {
    db_.execute([&](auto& conn) {
        db::TokenPools tp;
        conn(sqlpp::insert_into(tp).set(
            tp.licenseId      = license_id,
            tp.initialBalance = initial_balance,
            tp.currentBalance = initial_balance
        ));
    });
    return true;
}

bool LicenseService::attach_free_quota(int64_t license_id,
                                        int64_t amount,
                                        ResetPeriod reset_period) {
    db_.execute([&](auto& conn) {
        db::FreeQuotaConfigs fqc;
        conn(sqlpp::insert_into(fqc).set(
            fqc.licenseId   = license_id,
            fqc.amount      = amount,
            fqc.resetPeriod = to_string(reset_period)
        ));
    });
    return true;
}

std::optional<FullLicense> LicenseService::find_full_license(int64_t id) {
    std::optional<FullLicense> result;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        db::LicenseAppLinks lal;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(lo)).from(lo).where(lo.id == id))) {
            FullLicense fl;
            fl.object = row_to_license(row);
            for (const auto& link : conn(
                sqlpp::select(lal.appId).from(lal).where(lal.licenseId == id)))
                fl.object.app_ids.push_back(link.appId);
            result = std::move(fl);
        }
    });
    if (!result) return std::nullopt;
    auto& fl = *result;
    auto license_id = fl.object.id;

    fl.assignments = list_assignments(license_id);

    switch (fl.object.license_type) {
        case LicenseType::Subscription: {
            db_.execute([&](auto& conn) {
                db::Subscriptions s;
                for (const auto& row : conn(
                    sqlpp::select(sqlpp::all_of(s)).from(s).where(s.licenseId == license_id))) {
                    fl.subscription = Subscription{
                        .license_id  = row.licenseId,
                        .seats       = static_cast<int32_t>(row.seats),
                        .is_floating = row.isFloating,
                    };
                }
            });
            break;
        }
        case LicenseType::Token: {
            db_.execute([&](auto& conn) {
                db::TokenPools tp;
                for (const auto& row : conn(
                    sqlpp::select(sqlpp::all_of(tp)).from(tp).where(tp.licenseId == license_id))) {
                    fl.token_pool = TokenPool{
                        .license_id      = row.licenseId,
                        .initial_balance = row.initialBalance,
                        .current_balance = row.currentBalance,
                    };
                }
            });
            break;
        }
        case LicenseType::FreeQuota: {
            db_.execute([&](auto& conn) {
                db::FreeQuotaConfigs fqc;
                for (const auto& row : conn(
                    sqlpp::select(sqlpp::all_of(fqc)).from(fqc).where(fqc.licenseId == license_id))) {
                    fl.free_quota = FreeQuotaLicense{
                        .license_id   = row.licenseId,
                        .amount       = row.amount,
                        .reset_period = reset_period_from_string(std::string(row.resetPeriod)),
                    };
                }
            });
            break;
        }
        default: break;
    }
    return result;
}

std::vector<FullLicense> LicenseService::list_all() {
    std::vector<int64_t> ids;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        for (const auto& row : conn(sqlpp::select(lo.id).from(lo)))
            ids.push_back(row.id);
    });
    std::vector<FullLicense> results;
    for (auto id : ids) {
        auto fl = find_full_license(id);
        if (fl) results.push_back(std::move(*fl));
    }
    return results;
}

std::vector<FullLicense> LicenseService::list_for_owner(OwnerType owner_type, int64_t owner_id) {
    std::vector<int64_t> ids;
    db_.execute([&](auto& conn) {
        db::LicenseAssignments la;
        for (const auto& row : conn(
            sqlpp::select(la.licenseId).from(la).where(
                la.ownerType == to_string(owner_type) && la.ownerId == owner_id)))
            ids.push_back(row.licenseId);
    });
    std::vector<FullLicense> results;
    for (auto id : ids) {
        auto fl = find_full_license(id);
        if (fl) results.push_back(std::move(*fl));
    }
    return results;
}

std::vector<FullLicense> LicenseService::list_for_app(int64_t app_id) {
    std::vector<int64_t> ids;
    db_.execute([&](auto& conn) {
        db::LicenseAppLinks lal;
        for (const auto& row : conn(
            sqlpp::select(lal.licenseId).from(lal).where(lal.appId == app_id)))
            ids.push_back(row.licenseId);
    });
    std::vector<FullLicense> results;
    for (auto id : ids) {
        auto fl = find_full_license(id);
        if (fl && fl->object.is_active) results.push_back(std::move(*fl));
    }
    return results;
}

bool LicenseService::deactivate(int64_t license_id) {
    bool ok = false;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        auto res = conn(sqlpp::update(lo).set(lo.isActive = false).where(lo.id == license_id));
        ok = (res.affected_rows > 0);
    });
    return ok;
}

bool LicenseService::remove(int64_t license_id) {
    // token_transactions, free_quota_usage and floating_checkouts reference the
    // license without ON DELETE CASCADE — delete them explicitly first.
    db_.execute([&](auto& conn) {
        db::TokenTransactions tt;
        conn(sqlpp::delete_from(tt).where(tt.licenseId == license_id));
    });
    db_.execute([&](auto& conn) {
        db::FreeQuotaUsage fqu;
        conn(sqlpp::delete_from(fqu).where(fqu.licenseId == license_id));
    });
    db_.execute([&](auto& conn) {
        db::FloatingCheckouts fc;
        conn(sqlpp::delete_from(fc).where(fc.licenseId == license_id));
    });
    db_.execute([&](auto& conn) {
        db::LicenseAppLinks lal;
        conn(sqlpp::delete_from(lal).where(lal.licenseId == license_id));
    });
    bool ok = false;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        auto res = conn(sqlpp::delete_from(lo).where(lo.id == license_id));
        ok = (res.affected_rows > 0);
    });
    return ok;
}

LicenseCheckResult LicenseService::check_access(int64_t app_id,
                                                  int64_t user_id,
                                                  const std::vector<int64_t>& user_group_ids) {
    auto licenses = list_for_app(app_id);
    LicenseCheckResult result;

    for (auto& fl : licenses) {
        auto& lic = fl.object;
        if (!lic.is_active) continue;

        const LicenseAssignment* matching_assignment = nullptr;
        for (const auto& a : fl.assignments) {
            if (a.owner_type == OwnerType::User && a.owner_id == user_id) {
                matching_assignment = &a;
                break;
            }
            if (a.owner_type == OwnerType::Group) {
                for (auto gid : user_group_ids) {
                    if (gid == a.owner_id) { matching_assignment = &a; break; }
                }
            }
            if (matching_assignment) break;
        }
        if (!matching_assignment) continue;

        auto now_tp = std::chrono::system_clock::now();
        if (matching_assignment->start_date.has_value()
                && now_tp < matching_assignment->start_date.value()) continue;
        if (matching_assignment->end_date.has_value()
                && now_tp > matching_assignment->end_date.value()) continue;

        switch (lic.license_type) {
            case LicenseType::Subscription:
                if (check_subscription(lic, *matching_assignment, result)) return result;
                break;
            case LicenseType::Perpetual:
            case LicenseType::Addon:
                if (check_perpetual(lic, *matching_assignment, result)) return result;
                break;
            case LicenseType::Token:
                if (check_tokens(lic, user_id, result)) return result;
                break;
            case LicenseType::FreeQuota:
                if (check_free_quota(lic, user_id, result)) return result;
                break;
        }
    }
    result.granted = false;
    result.reason  = "No valid license found";
    return result;
}

bool LicenseService::check_subscription(const LicenseObject& lic,
                                         const LicenseAssignment& assignment,
                                         LicenseCheckResult& out) {
    bool found = false;
    db_.execute([&](auto& conn) {
        db::Subscriptions s;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(s)).from(s).where(s.licenseId == lic.id))) {
            auto now_tp = std::chrono::system_clock::now();
            if (assignment.start_date.has_value() && now_tp < assignment.start_date.value()) continue;
            if (assignment.end_date.has_value() && now_tp > assignment.end_date.value()) continue;
            if (row.isFloating) {
                int64_t active = 0;
                db::FloatingCheckouts fc;
                for (const auto& r2 : conn(
                    sqlpp::select(sqlpp::count(fc.id).as(sqlpp::alias::a)).from(fc).where(
                        fc.licenseId == lic.id && fc.expiresAt > now_tp)))
                    active = r2.a;
                if (active >= row.seats) continue;
            }
            out.granted      = true;
            out.license_type = to_string(lic.license_type);
            found = true;
        }
    });
    return found;
}

bool LicenseService::check_perpetual(const LicenseObject& lic,
                                     const LicenseAssignment& assignment,
                                     LicenseCheckResult& out) {
    auto now_tp = std::chrono::system_clock::now();
    if (assignment.start_date.has_value() && now_tp < assignment.start_date.value()) return false;
    if (assignment.end_date.has_value()   && now_tp > assignment.end_date.value())   return false;
    out.granted      = true;
    out.license_type = to_string(lic.license_type);
    return true;
}

bool LicenseService::check_tokens(const LicenseObject& lic,
                                   int64_t,
                                   LicenseCheckResult& out) {
    bool found = false;
    db_.execute([&](auto& conn) {
        db::TokenPools tp;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(tp)).from(tp).where(tp.licenseId == lic.id))) {
            if (row.currentBalance > 0) {
                out.granted      = true;
                out.license_type = "token";
                found = true;
            }
        }
    });
    return found;
}

bool LicenseService::check_free_quota(const LicenseObject& lic,
                                       int64_t user_id,
                                       LicenseCheckResult& out) {
    reset_quota_if_needed(lic.id, user_id);
    bool found = false;
    db_.execute([&](auto& conn) {
        db::FreeQuotaConfigs fqc;
        db::FreeQuotaUsage fqu;
        int64_t quota = 0;
        int64_t used  = 0;
        bool has_usage_row = false;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(fqc)).from(fqc).where(fqc.licenseId == lic.id)))
            quota = row.amount;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(fqu)).from(fqu).where(
                fqu.licenseId == lic.id && fqu.userId == user_id))) {
            used = row.usedAmount;
            has_usage_row = true;
        }
        if (quota > used) {
            // Each granted check consumes exactly one unit of quota. The global
            // DB mutex serializes read-modify-write within one process, which is
            // the supported deployment. Multiple instances sharing a database
            // are NOT safe here: the usage UNIQUE key includes period_start, so
            // racing first-use inserts would create duplicate usage rows.
            bool granted = false;
            if (!has_usage_row) {
                // First check for this user/license: create the usage row,
                // consuming one unit.
                try {
                    conn(sqlpp::insert_into(fqu).set(
                        fqu.userId      = user_id,
                        fqu.licenseId   = lic.id,
                        fqu.usedAmount  = static_cast<int64_t>(1),
                        fqu.periodStart = std::chrono::system_clock::now()
                    ));
                    granted = true;
                } catch (const std::exception&) {
                    // Lost a first-use race: another instance created the row.
                    has_usage_row = true;
                }
            }
            if (!granted && has_usage_row) {
                int64_t current = 0;
                for (const auto& row : conn(
                    sqlpp::select(fqu.usedAmount).from(fqu).where(
                        fqu.licenseId == lic.id && fqu.userId == user_id)))
                    current = row.usedAmount;
                if (quota > current) {
                    auto res = conn(sqlpp::update(fqu).set(
                        fqu.usedAmount = fqu.usedAmount + 1
                    ).where(fqu.licenseId == lic.id && fqu.userId == user_id
                            && fqu.usedAmount == current));
                    granted = (res.affected_rows > 0);
                }
            }
            if (granted) {
                out.granted      = true;
                out.license_type = "free_quota";
                found = true;
            }
        }
    });
    return found;
}

void LicenseService::reset_quota_if_needed(int64_t license_id, int64_t user_id) {
    db_.execute([&](auto& conn) {
        db::FreeQuotaConfigs fqc;
        db::FreeQuotaUsage fqu;
        std::string period;
        for (const auto& row : conn(
            sqlpp::select(fqc.resetPeriod).from(fqc).where(fqc.licenseId == license_id)))
            period = std::string(row.resetPeriod);

        auto rp = reset_period_from_string(period);
        if (rp == ResetPeriod::Never) return;

        auto now_tp = std::chrono::system_clock::now();
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(fqu)).from(fqu).where(
                fqu.licenseId == license_id && fqu.userId == user_id))) {
            auto reset_at = row.resetAt.has_value() ? row.resetAt.value() : row.periodStart;
            if (now_tp >= reset_at) {
                auto next_reset = rp == ResetPeriod::Monthly
                    ? now_tp + std::chrono::hours(24 * 31)
                    : now_tp + std::chrono::hours(24 * 365);
                conn(sqlpp::update(fqu).set(
                    fqu.usedAmount  = static_cast<int64_t>(0),
                    fqu.periodStart = now_tp,
                    fqu.resetAt     = next_reset
                ).where(fqu.licenseId == license_id && fqu.userId == user_id));
            }
        }
    });
}

bool LicenseService::has_active_assignment(int64_t license_id,
                                            int64_t user_id,
                                            const std::vector<int64_t>& group_ids) {
    bool has = false;
    db_.execute([&](auto& conn) {
        db::LicenseObjects lo;
        db::LicenseAssignments la;
        auto now_tp = std::chrono::system_clock::now();

        bool license_active = false;
        for (const auto& row : conn(
            sqlpp::select(lo.isActive).from(lo).where(lo.id == license_id)))
            license_active = row.isActive;
        if (!license_active) return;

        for (const auto& row : conn(
            sqlpp::select(la.ownerType, la.ownerId, la.startDate, la.endDate)
            .from(la).where(la.licenseId == license_id))) {
            if (row.startDate.has_value() && now_tp < row.startDate.value()) continue;
            if (row.endDate.has_value() && now_tp > row.endDate.value()) continue;
            if (std::string(row.ownerType) == "user" && row.ownerId == user_id) {
                has = true;
                return;
            }
            if (std::string(row.ownerType) == "group") {
                for (auto gid : group_ids) {
                    if (row.ownerId == gid) {
                        has = true;
                        return;
                    }
                }
            }
        }
    });
    return has;
}

bool LicenseService::consume_tokens(const TokenConsumeRequest& req) {
    if (req.amount <= 0) return false;
    bool ok = false;
    db_.execute([&](auto& conn) {
        db::TokenPools tp;
        // Atomic: only decrement if balance is sufficient
        auto res = conn(sqlpp::update(tp).set(
            tp.currentBalance = tp.currentBalance - req.amount
        ).where(tp.licenseId == req.license_id && tp.currentBalance >= req.amount));

        if (res.affected_rows > 0) {
            db::TokenTransactions tt;
            conn(sqlpp::insert_into(tt).set(
                tt.licenseId = req.license_id,
                tt.userId    = req.user_id,
                tt.amount    = -req.amount,
                tt.reason    = req.reason,
                tt.createdAt = std::chrono::system_clock::now()
            ));
            ok = true;
        }
    });
    return ok;
}

LicenseCheckResult LicenseService::floating_checkout(const FloatingCheckoutRequest& req) {
    LicenseCheckResult result;
    db_.execute([&](auto& conn) {
        db::Subscriptions s;
        db::FloatingCheckouts fc;
        int32_t seats    = 0;
        bool is_floating = false;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::all_of(s)).from(s).where(s.licenseId == req.license_id))) {
            seats       = static_cast<int32_t>(row.seats);
            is_floating = row.isFloating;
        }
        if (!is_floating) {
            result.reason = "License is not a floating subscription";
            return;
        }

        auto now_tp = std::chrono::system_clock::now();
        int64_t active = 0;
        for (const auto& row : conn(
            sqlpp::select(sqlpp::count(fc.id).as(sqlpp::alias::a)).from(fc).where(
                fc.licenseId == req.license_id && fc.expiresAt > now_tp)))
            active = row.a;

        if (active >= seats) {
            result.reason = "No floating seats available";
            return;
        }

        auto expires = now_tp + std::chrono::seconds(req.ttl_seconds);
        conn(sqlpp::delete_from(fc).where(
            fc.licenseId == req.license_id && fc.userId == req.user_id));
        conn(sqlpp::insert_into(fc).set(
            fc.licenseId     = req.license_id,
            fc.userId        = req.user_id,
            fc.checkedOutAt  = now_tp,
            fc.expiresAt     = expires
        ));
        result.granted      = true;
        result.license_type = "subscription";
    });
    return result;
}

bool LicenseService::floating_checkin(int64_t license_id, int64_t user_id) {
    bool ok = false;
    db_.execute([&](auto& conn) {
        db::FloatingCheckouts fc;
        auto res = conn(sqlpp::delete_from(fc).where(
            fc.licenseId == license_id && fc.userId == user_id));
        ok = (res.affected_rows > 0);
    });
    return ok;
}

void LicenseService::expire_floating_checkouts() {
    db_.execute([&](auto& conn) {
        db::FloatingCheckouts fc;
        conn(sqlpp::delete_from(fc).where(
            fc.expiresAt < std::chrono::system_clock::now()));
    });
}

}
