#pragma once

#include <optional>
#include <string>
#include <vector>

#include "auth/JwtVerifier.hpp"
#include "database/Database.hpp"
#include "models/Models.hpp"

namespace license_server {

class UserService {
public:
    explicit UserService(Database& db);

    User        upsert_from_claims(const JwtClaims& claims);
    std::optional<User> find_by_id(int64_t id);
    std::optional<User> find_by_external_id(const std::string& external_id);
    std::vector<User>   list_all();

    bool is_global_admin(const User& user, const std::string& admin_group) const;

private:
    Database& db_;
    void sync_groups(int64_t user_id, const std::vector<std::string>& groups);
};

}
