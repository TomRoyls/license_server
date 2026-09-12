#include "Config.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <ryml.hpp>
#include <ryml_std.hpp>

namespace license_server {

namespace {

std::string env_or(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : fallback;
}

bool env_bool(const char* name, bool fallback) {
    const char* v = std::getenv(name);
    if (!v) return fallback;
    std::string s(v);
    return s == "1" || s == "true" || s == "yes";
}

uint16_t env_uint16(const char* name, uint16_t fallback) {
    const char* v = std::getenv(name);
    if (!v) return fallback;
    return static_cast<uint16_t>(std::stoul(v));
}

std::string ryml_str(const ryml::ConstNodeRef& node) {
    auto val = node.val();
    return std::string(val.str, val.len);
}

bool node_has(const ryml::ConstNodeRef& node, const char* key) {
    return node.valid() && !node.is_seed() && node.has_child(ryml::to_csubstr(key));
}

ryml::ConstNodeRef child(const ryml::ConstNodeRef& node, const char* key) {
    return node[ryml::to_csubstr(key)];
}

}

void Config::load_yaml(Config& cfg, const std::string& path) {
    std::ifstream f(path);
    if (!f.is_open()) return;

    std::string content((std::istreambuf_iterator<char>(f)),
                         std::istreambuf_iterator<char>());

    ryml::Tree tree;
    try {
        tree = ryml::parse_in_arena(ryml::to_csubstr(content));
    } catch (const std::exception& e) {
        throw std::runtime_error("Failed to parse config.yml: " + std::string(e.what()));
    }

    auto root = tree.rootref();

    if (node_has(root, "server")) {
        auto s = child(root, "server");
        if (node_has(s, "host"))       cfg.server.host       = ryml_str(child(s, "host"));
        if (node_has(s, "port"))       child(s, "port") >> cfg.server.port;
        if (node_has(s, "static_dir")) cfg.server.static_dir = ryml_str(child(s, "static_dir"));
        if (node_has(s, "debug"))      child(s, "debug") >> cfg.server.debug;
    }

    if (node_has(root, "database")) {
        auto d = child(root, "database");
        if (node_has(d, "type")) {
            std::string t = ryml_str(child(d, "type"));
            if (t == "mysql" || t == "mariadb")
                cfg.database.type = DatabaseType::MariaDB;
            else
                cfg.database.type = DatabaseType::SQLite;
        }
        if (node_has(d, "path"))     cfg.database.sqlite_path = ryml_str(child(d, "path"));
        if (node_has(d, "host"))     cfg.database.db_host     = ryml_str(child(d, "host"));
        if (node_has(d, "port"))     child(d, "port") >> cfg.database.db_port;
        if (node_has(d, "user"))     cfg.database.db_user     = ryml_str(child(d, "user"));
        if (node_has(d, "password")) cfg.database.db_password = ryml_str(child(d, "password"));
        if (node_has(d, "database")) cfg.database.db_name     = ryml_str(child(d, "database"));
        if (node_has(d, "pool_size"))child(d, "pool_size") >> cfg.database.pool_size;
    }

    if (node_has(root, "oauth")) {
        auto o = child(root, "oauth");
        if (node_has(o, "discovery_url"))          cfg.oauth.discovery_url          = ryml_str(child(o, "discovery_url"));
        if (node_has(o, "authorization_endpoint")) cfg.oauth.authorization_endpoint = ryml_str(child(o, "authorization_endpoint"));
        if (node_has(o, "token_endpoint"))         cfg.oauth.token_endpoint         = ryml_str(child(o, "token_endpoint"));
        if (node_has(o, "userinfo_endpoint"))      cfg.oauth.userinfo_endpoint      = ryml_str(child(o, "userinfo_endpoint"));
        if (node_has(o, "client_id"))              cfg.oauth.client_id              = ryml_str(child(o, "client_id"));
        if (node_has(o, "client_secret"))          cfg.oauth.client_secret          = ryml_str(child(o, "client_secret"));
        if (node_has(o, "redirect_uri"))           cfg.oauth.redirect_uri           = ryml_str(child(o, "redirect_uri"));
        if (node_has(o, "scopes"))                 cfg.oauth.scopes                 = ryml_str(child(o, "scopes"));
        if (node_has(o, "groups_claim"))           cfg.oauth.groups_claim           = ryml_str(child(o, "groups_claim"));
        if (node_has(o, "admin_group"))            cfg.oauth.admin_group            = ryml_str(child(o, "admin_group"));
        if (node_has(o, "group_admin_suffix"))     cfg.oauth.group_admin_suffix     = ryml_str(child(o, "group_admin_suffix"));
    }

    if (node_has(root, "jwt")) {
        auto j = child(root, "jwt");
        if (node_has(j, "key_source")) {
            std::string ks = ryml_str(child(j, "key_source"));
            if (ks == "pem_file")  cfg.jwt.key_source = JwtKeySource::PemFile;
            else if (ks == "secret") cfg.jwt.key_source = JwtKeySource::Secret;
            else                   cfg.jwt.key_source = JwtKeySource::JWKS;
        }
        if (node_has(j, "jwks_url"))  cfg.jwt.jwks_url  = ryml_str(child(j, "jwks_url"));
        if (node_has(j, "pem_file"))  cfg.jwt.pem_file  = ryml_str(child(j, "pem_file"));
        if (node_has(j, "secret"))    cfg.jwt.secret    = ryml_str(child(j, "secret"));
        if (node_has(j, "issuer"))    cfg.jwt.issuer    = ryml_str(child(j, "issuer"));
        if (node_has(j, "audience"))  cfg.jwt.audience  = ryml_str(child(j, "audience"));
        if (node_has(j, "jwks_refresh_interval_seconds"))
            child(j, "jwks_refresh_interval_seconds") >> cfg.jwt.jwks_refresh_interval_seconds;
    }

    if (node_has(root, "free_quota")) {
        auto fq = child(root, "free_quota");
        if (node_has(fq, "monthly_reset_day"))
            child(fq, "monthly_reset_day") >> cfg.free_quota.monthly_reset_day;
    }
}

void Config::apply_env_overrides(Config& cfg) {
    cfg.server.host       = env_or("LS_SERVER_HOST",       cfg.server.host);
    cfg.server.port       = env_uint16("LS_SERVER_PORT",   cfg.server.port);
    cfg.server.static_dir = env_or("LS_STATIC_DIR",        cfg.server.static_dir);
    cfg.server.debug      = env_bool("LS_DEBUG",           cfg.server.debug);

    {
        const char* t = std::getenv("LS_DB_TYPE");
        if (t) {
            std::string ts(t);
            cfg.database.type = (ts == "mysql" || ts == "mariadb")
                                 ? DatabaseType::MariaDB : DatabaseType::SQLite;
        }
    }
    cfg.database.sqlite_path = env_or("LS_DB_PATH",     cfg.database.sqlite_path);
    cfg.database.db_host     = env_or("LS_DB_HOST",     cfg.database.db_host);
    cfg.database.db_port     = env_uint16("LS_DB_PORT", cfg.database.db_port);
    cfg.database.db_user     = env_or("LS_DB_USER",     cfg.database.db_user);
    cfg.database.db_password = env_or("LS_DB_PASSWORD", cfg.database.db_password);
    cfg.database.db_name     = env_or("LS_DB_NAME",     cfg.database.db_name);

    cfg.oauth.discovery_url  = env_or("LS_OAUTH_DISCOVERY_URL", cfg.oauth.discovery_url);
    cfg.oauth.client_id      = env_or("LS_OAUTH_CLIENT_ID",     cfg.oauth.client_id);
    cfg.oauth.client_secret  = env_or("LS_OAUTH_CLIENT_SECRET", cfg.oauth.client_secret);
    cfg.oauth.redirect_uri   = env_or("LS_OAUTH_REDIRECT_URI",  cfg.oauth.redirect_uri);
    cfg.oauth.admin_group    = env_or("LS_OAUTH_ADMIN_GROUP",   cfg.oauth.admin_group);

    cfg.jwt.jwks_url = env_or("LS_JWT_JWKS_URL", cfg.jwt.jwks_url);
    cfg.jwt.issuer   = env_or("LS_JWT_ISSUER",   cfg.jwt.issuer);
    cfg.jwt.audience = env_or("LS_JWT_AUDIENCE", cfg.jwt.audience);
    cfg.jwt.secret   = env_or("LS_JWT_SECRET",   cfg.jwt.secret);

    {
        const char* ks = std::getenv("LS_JWT_KEY_SOURCE");
        if (ks) {
            std::string kss(ks);
            if (kss == "jwks" || kss == "pem_file" || kss == "secret") {
                if (kss == "pem_file")    cfg.jwt.key_source = JwtKeySource::PemFile;
                else if (kss == "secret") cfg.jwt.key_source = JwtKeySource::Secret;
                else                      cfg.jwt.key_source = JwtKeySource::JWKS;
            } else {
                std::cerr << "[warn] Invalid LS_JWT_KEY_SOURCE value '" << kss
                          << "' (expected jwks, pem_file, or secret) — ignoring\n";
            }
        }
    }
}

Config Config::load(const std::string& file_path) {
    Config cfg;

    std::string path = file_path;
    if (path.empty()) {
        const char* env_path = std::getenv("LICENSE_SERVER_CONFIG");
        path = env_path ? env_path : "config.yml";
    }

    if (std::filesystem::exists(path)) {
        load_yaml(cfg, path);
    }

    apply_env_overrides(cfg);

    if (cfg.oauth.client_id.empty()) {
        std::cerr << "[warn] OAuth client_id is not configured\n";
    }

    return cfg;
}

}
