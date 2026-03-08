#pragma once

#include <optional>
#include <string>
#include <vector>

#include "database/Database.hpp"
#include "models/Models.hpp"

namespace license_server {

class AppService {
public:
    explicit AppService(Database& db);

    App                 create(const std::string& slug, const std::string& name,
                               const std::optional<std::string>& description = std::nullopt);
    std::optional<App>  find_by_id(int64_t id);
    std::optional<App>  find_by_slug(const std::string& slug);
    std::vector<App>    list_all();
    bool                update(int64_t id, const std::string& name,
                               const std::optional<std::string>& description);
    bool                remove(int64_t id);

private:
    Database& db_;
    template<typename Row>
    App row_to_app(const Row& row) const;
};

}
