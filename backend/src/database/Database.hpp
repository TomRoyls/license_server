#pragma once

#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <variant>

#include <sqlpp23/sqlite3/database/connection.h>
#include <sqlpp23/mysql/database/connection.h>

#include "config/Config.hpp"

namespace license_server {

using SqliteConnection = sqlpp::sqlite3::connection;
using MariaDbConnection = sqlpp::mysql::connection;
using AnyConnection = std::variant<SqliteConnection, MariaDbConnection>;

class Database {
public:
    explicit Database(const DatabaseConfig& cfg);

    template<typename F>
    auto execute(F&& f) {
        std::lock_guard lock(db_mutex_);
        return std::visit(std::forward<F>(f), conn_);
    }

    void run_migrations();

private:
    void init_sqlite(const DatabaseConfig& cfg);
    void init_mariadb(const DatabaseConfig& cfg);
    void create_tables_sqlite(SqliteConnection& conn);
    void create_tables_mariadb(MariaDbConnection& conn);

    AnyConnection conn_;
    mutable std::mutex db_mutex_;
};

}
