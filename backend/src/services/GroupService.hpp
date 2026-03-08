#pragma once

#include <optional>
#include <string>
#include <vector>

#include "database/Database.hpp"
#include "models/Models.hpp"

namespace license_server {

class GroupService {
public:
    explicit GroupService(Database& db);

    Group                create(const std::string& external_id, const std::string& name);
    std::optional<Group> find_by_id(int64_t id);
    std::optional<Group> find_by_external_id(const std::string& external_id);
    std::vector<Group>   list_all();
    std::vector<User>    members(int64_t group_id);
    bool                 remove(int64_t id);

    bool is_group_admin(const std::vector<std::string>& user_groups,
                        const std::string& group_external_id,
                        const std::string& admin_suffix) const;

private:
    Database& db_;
};

}
