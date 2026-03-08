#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace license_server {

struct ServerConfig {
    std::string host{"0.0.0.0"};
    uint16_t    port{8080};
    std::string static_dir{"./static"};
    bool        debug{false};
};

enum class DatabaseType { SQLite, MariaDB };

struct DatabaseConfig {
    DatabaseType type{DatabaseType::SQLite};
    std::string  sqlite_path{"./data/license.db"};
    std::string  db_host{"localhost"};
    uint16_t     db_port{3306};
    std::string  db_user{"license_server"};
    std::string  db_password;
    std::string  db_name{"license_server"};
    uint32_t     pool_size{10};
};

struct OAuthConfig {
    std::string discovery_url;
    std::string authorization_endpoint;
    std::string token_endpoint;
    std::string userinfo_endpoint;
    std::string client_id;
    std::string client_secret;
    std::string redirect_uri;
    std::string scopes{"openid profile email"};
    std::string groups_claim{"groups"};
    std::string admin_group{"license-admins"};
    std::string group_admin_suffix{"-admin"};
};

enum class JwtKeySource { JWKS, PemFile, Secret };

struct JwtConfig {
    JwtKeySource             key_source{JwtKeySource::JWKS};
    std::string              jwks_url;
    std::string              pem_file;
    std::string              secret;
    std::string              issuer;
    std::string              audience;
    std::vector<std::string> algorithms{"RS256", "ES256"};
    uint32_t                 jwks_refresh_interval_seconds{3600};
};

struct FreeQuotaConfig {
    uint8_t monthly_reset_day{1};
};

struct Config {
    ServerConfig    server;
    DatabaseConfig  database;
    OAuthConfig     oauth;
    JwtConfig       jwt;
    FreeQuotaConfig free_quota;

    static Config load(const std::string& file_path = "");

private:
    static void apply_env_overrides(Config& cfg);
    static void load_yaml(Config& cfg, const std::string& path);
};

}
