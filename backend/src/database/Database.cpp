#include "Database.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include <sqlpp23/sqlite3/database/connection.h>
#include <sqlpp23/mysql/database/connection.h>

namespace license_server {

static const char* SQLITE_DDL = R"SQL(
CREATE TABLE IF NOT EXISTS apps (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    slug TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    external_id TEXT NOT NULL UNIQUE,
    email TEXT,
    display_name TEXT,
    last_seen_at DATETIME DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE IF NOT EXISTS groups (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    external_id TEXT NOT NULL UNIQUE,
    name TEXT NOT NULL
);
CREATE TABLE IF NOT EXISTS group_members (
    group_id INTEGER NOT NULL REFERENCES groups(id) ON DELETE CASCADE,
    user_id  INTEGER NOT NULL REFERENCES users(id)  ON DELETE CASCADE,
    PRIMARY KEY (group_id, user_id)
);
CREATE TABLE IF NOT EXISTS license_objects (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    name         TEXT    NOT NULL,
    license_type TEXT    NOT NULL,
    is_active    INTEGER NOT NULL DEFAULT 1,
    created_at   DATETIME DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE IF NOT EXISTS license_assignments (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    license_id  INTEGER NOT NULL REFERENCES license_objects(id) ON DELETE CASCADE,
    owner_type  TEXT    NOT NULL,
    owner_id    INTEGER NOT NULL,
    assigned_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(license_id, owner_type, owner_id)
);
CREATE TABLE IF NOT EXISTS subscriptions (
    license_id  INTEGER PRIMARY KEY REFERENCES license_objects(id) ON DELETE CASCADE,
    start_date  DATETIME NOT NULL,
    end_date    DATETIME,
    renew_date  DATETIME,
    seats       INTEGER  NOT NULL DEFAULT 1,
    is_floating INTEGER  NOT NULL DEFAULT 0
);
CREATE TABLE IF NOT EXISTS token_pools (
    license_id       INTEGER PRIMARY KEY REFERENCES license_objects(id) ON DELETE CASCADE,
    initial_balance  INTEGER NOT NULL,
    current_balance  INTEGER NOT NULL
);
CREATE TABLE IF NOT EXISTS token_transactions (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    license_id  INTEGER  NOT NULL REFERENCES license_objects(id),
    user_id     INTEGER  NOT NULL REFERENCES users(id),
    amount      INTEGER  NOT NULL,
    reason      TEXT,
    created_at  DATETIME DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE IF NOT EXISTS free_quota_configs (
    license_id    INTEGER PRIMARY KEY REFERENCES license_objects(id) ON DELETE CASCADE,
    amount        INTEGER NOT NULL,
    reset_period  TEXT    NOT NULL
);
CREATE TABLE IF NOT EXISTS free_quota_usage (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id      INTEGER  NOT NULL REFERENCES users(id),
    license_id   INTEGER  NOT NULL REFERENCES license_objects(id),
    used_amount  INTEGER  NOT NULL DEFAULT 0,
    period_start DATETIME NOT NULL,
    reset_at     DATETIME,
    UNIQUE(user_id, license_id, period_start)
);
CREATE TABLE IF NOT EXISTS license_app_links (
    license_id INTEGER NOT NULL REFERENCES license_objects(id) ON DELETE CASCADE,
    app_id     INTEGER NOT NULL REFERENCES apps(id) ON DELETE CASCADE,
    PRIMARY KEY (license_id, app_id)
);
CREATE TABLE IF NOT EXISTS floating_checkouts (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    license_id     INTEGER  NOT NULL REFERENCES license_objects(id),
    user_id        INTEGER  NOT NULL REFERENCES users(id),
    checked_out_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    expires_at     DATETIME NOT NULL
);
CREATE TABLE IF NOT EXISTS web_sessions (
    id            TEXT     PRIMARY KEY,
    user_id       INTEGER  NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    access_token  TEXT     NOT NULL,
    refresh_token TEXT,
    expires_at    DATETIME NOT NULL,
    created_at    DATETIME DEFAULT CURRENT_TIMESTAMP
);
)SQL";

static const char* MARIADB_SCHEMA = R"SQL(
CREATE TABLE IF NOT EXISTS apps (
    id          BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    slug        VARCHAR(100) NOT NULL,
    name        VARCHAR(255) NOT NULL,
    description TEXT,
    created_at  DATETIME DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_apps_slug (slug)
);
CREATE TABLE IF NOT EXISTS users (
    id           BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    external_id  VARCHAR(255) NOT NULL,
    email        VARCHAR(255),
    display_name VARCHAR(255),
    last_seen_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_users_ext (external_id)
);
CREATE TABLE IF NOT EXISTS `groups` (
    id          BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    external_id VARCHAR(255) NOT NULL,
    name        VARCHAR(255) NOT NULL,
    UNIQUE KEY uq_groups_ext (external_id)
);
CREATE TABLE IF NOT EXISTS group_members (
    group_id BIGINT UNSIGNED NOT NULL,
    user_id  BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (group_id, user_id),
    CONSTRAINT fk_gm_group FOREIGN KEY (group_id) REFERENCES `groups`(id) ON DELETE CASCADE,
    CONSTRAINT fk_gm_user  FOREIGN KEY (user_id)  REFERENCES users(id)    ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS license_objects (
    id           BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    name         VARCHAR(255) NOT NULL,
    license_type VARCHAR(20)  NOT NULL,
    is_active    TINYINT(1) NOT NULL DEFAULT 1,
    created_at   DATETIME DEFAULT CURRENT_TIMESTAMP
);
CREATE TABLE IF NOT EXISTS license_assignments (
    id          BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    license_id  BIGINT UNSIGNED NOT NULL,
    owner_type  VARCHAR(10)  NOT NULL,
    owner_id    BIGINT UNSIGNED NOT NULL,
    assigned_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    UNIQUE KEY uq_la (license_id, owner_type, owner_id),
    CONSTRAINT fk_la_license FOREIGN KEY (license_id) REFERENCES license_objects(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS subscriptions (
    license_id  BIGINT UNSIGNED PRIMARY KEY,
    start_date  DATETIME NOT NULL,
    end_date    DATETIME,
    renew_date  DATETIME,
    seats       INT NOT NULL DEFAULT 1,
    is_floating TINYINT(1) NOT NULL DEFAULT 0,
    CONSTRAINT fk_sub_license FOREIGN KEY (license_id) REFERENCES license_objects(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS token_pools (
    license_id       BIGINT UNSIGNED PRIMARY KEY,
    initial_balance  BIGINT NOT NULL,
    current_balance  BIGINT NOT NULL,
    CONSTRAINT fk_tp_license FOREIGN KEY (license_id) REFERENCES license_objects(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS token_transactions (
    id          BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    license_id  BIGINT UNSIGNED NOT NULL,
    user_id     BIGINT UNSIGNED NOT NULL,
    amount      BIGINT NOT NULL,
    reason      TEXT,
    created_at  DATETIME DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_tt_license FOREIGN KEY (license_id) REFERENCES license_objects(id),
    CONSTRAINT fk_tt_user    FOREIGN KEY (user_id)    REFERENCES users(id)
);
CREATE TABLE IF NOT EXISTS free_quota_configs (
    license_id   BIGINT UNSIGNED PRIMARY KEY,
    amount       BIGINT NOT NULL,
    reset_period VARCHAR(10) NOT NULL,
    CONSTRAINT fk_fqc_license FOREIGN KEY (license_id) REFERENCES license_objects(id) ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS free_quota_usage (
    id           BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    user_id      BIGINT UNSIGNED NOT NULL,
    license_id   BIGINT UNSIGNED NOT NULL,
    used_amount  BIGINT NOT NULL DEFAULT 0,
    period_start DATETIME NOT NULL,
    reset_at     DATETIME,
    UNIQUE KEY uq_quota_usage (user_id, license_id, period_start),
    CONSTRAINT fk_fqu_user    FOREIGN KEY (user_id)    REFERENCES users(id),
    CONSTRAINT fk_fqu_license FOREIGN KEY (license_id) REFERENCES license_objects(id)
);
CREATE TABLE IF NOT EXISTS license_app_links (
    license_id BIGINT UNSIGNED NOT NULL,
    app_id     BIGINT UNSIGNED NOT NULL,
    PRIMARY KEY (license_id, app_id),
    CONSTRAINT fk_lal_license FOREIGN KEY (license_id) REFERENCES license_objects(id) ON DELETE CASCADE,
    CONSTRAINT fk_lal_app     FOREIGN KEY (app_id)     REFERENCES apps(id)            ON DELETE CASCADE
);
CREATE TABLE IF NOT EXISTS floating_checkouts (
    id             BIGINT UNSIGNED PRIMARY KEY AUTO_INCREMENT,
    license_id     BIGINT UNSIGNED NOT NULL,
    user_id        BIGINT UNSIGNED NOT NULL,
    checked_out_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    expires_at     DATETIME NOT NULL,
    CONSTRAINT fk_fc_license FOREIGN KEY (license_id) REFERENCES license_objects(id),
    CONSTRAINT fk_fc_user    FOREIGN KEY (user_id)    REFERENCES users(id)
);
CREATE TABLE IF NOT EXISTS web_sessions (
    id            VARCHAR(128)    PRIMARY KEY,
    user_id       BIGINT UNSIGNED NOT NULL,
    access_token  TEXT            NOT NULL,
    refresh_token TEXT,
    expires_at    DATETIME        NOT NULL,
    created_at    DATETIME        DEFAULT CURRENT_TIMESTAMP,
    CONSTRAINT fk_ws_user FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
);
)SQL";

template<typename Conn>
static void exec_script(Conn& conn, std::string_view sql) {
    size_t pos = 0;
    while (pos < sql.size()) {
        size_t end = sql.find(';', pos);
        if (end == std::string_view::npos) break;
        std::string stmt(sql.substr(pos, end - pos + 1));
        bool blank = true;
        for (unsigned char c : stmt)
            if (!std::isspace(c) && c != ';') { blank = false; break; }
        if (!blank) conn(stmt);
        pos = end + 1;
    }
}

Database::Database(const DatabaseConfig& cfg) {
    if (cfg.type == DatabaseType::SQLite) {
        init_sqlite(cfg);
    } else {
        init_mariadb(cfg);
    }
}

void Database::init_sqlite(const DatabaseConfig& cfg) {
    std::filesystem::create_directories(
        std::filesystem::path(cfg.sqlite_path).parent_path());

    sqlpp::sqlite3::connection_config cc;
    cc.path_to_database = cfg.sqlite_path;
    cc.flags = SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE;

    conn_ = SqliteConnection(cc);
}

void Database::init_mariadb(const DatabaseConfig& cfg) {
    auto cc = std::make_shared<sqlpp::mysql::connection_config>();
    cc->host     = cfg.db_host;
    cc->port     = cfg.db_port;
    cc->user     = cfg.db_user;
    cc->password = cfg.db_password;
    cc->database = cfg.db_name;

    conn_ = MariaDbConnection(cc);
}

void Database::run_migrations() {
    std::visit([](auto& conn) {
        using T = std::decay_t<decltype(conn)>;
        if constexpr (std::is_same_v<T, SqliteConnection>) {
            exec_script(conn, SQLITE_DDL);
            conn("PRAGMA journal_mode=WAL");
            conn("PRAGMA foreign_keys=ON");
        } else {
            exec_script(conn, MARIADB_SCHEMA);
        }
    }, conn_);
}

}
