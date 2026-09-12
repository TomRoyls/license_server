#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>

#include <crow.h>

#include "api/Router.hpp"
#include "api/handlers/AppHandler.hpp"
#include "api/handlers/GroupHandler.hpp"
#include "api/handlers/LicenseCheckHandler.hpp"
#include "api/handlers/LicenseHandler.hpp"
#include "api/handlers/OAuthHandler.hpp"
#include "api/middleware/AuthMiddleware.hpp"
#include "auth/JwksManager.hpp"
#include "auth/JwtVerifier.hpp"
#include "auth/OAuthManager.hpp"
#include "config/Config.hpp"
#include "database/Database.hpp"
#include "services/AppService.hpp"
#include "services/GroupService.hpp"
#include "services/LicenseService.hpp"
#include "services/UserService.hpp"
#include "session/SessionManager.hpp"

namespace fs = std::filesystem;
using namespace license_server;

// Background expiry loop — runs every 60 seconds to clean up stale floating
// checkouts and expired sessions
static std::atomic<bool> g_running{true};

static void expiry_loop(LicenseService& licenses, SessionManager& sessions) {
    while (g_running.load(std::memory_order_relaxed)) {
        for (int i = 0; i < 60 && g_running.load(std::memory_order_relaxed); ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        if (g_running.load(std::memory_order_relaxed)) {
            try {
                licenses.expire_floating_checkouts();
            } catch (const std::exception& e) {
                std::cerr << "[expiry] " << e.what() << "\n";
            }
            try {
                sessions.purge_expired();
            } catch (const std::exception& e) {
                std::cerr << "[expiry] " << e.what() << "\n";
            }
        }
    }
}

static void print_usage(const char* argv0) {
    std::cerr << "Usage: " << argv0 << " [config_file] [--config config_file]\n"
              << "  config_file           Path to YAML config file (default: config.yml)\n"
              << "  --config config_file  Explicit path to YAML config file\n"
              << "\nAll config options can also be set via environment variables.\n"
              << "See config.yml.example for available options.\n";
}

int main(int argc, char* argv[]) {
    // ── Config ────────────────────────────────────────────────────────────────
    std::string config_path;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        }
        if (arg == "--config" || arg == "-c") {
            if (i + 1 >= argc || !config_path.empty()) {
                print_usage(argv[0]);
                return 1;
            }
            config_path = argv[++i];
            continue;
        }
        if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Error: unknown option '" << arg << "'\n";
            print_usage(argv[0]);
            return 1;
        }
        if (!config_path.empty()) {
            print_usage(argv[0]);
            return 1;
        }
        config_path = arg;
    }

    Config cfg;
    try {
        cfg = Config::load(config_path);
    } catch (const std::exception& e) {
        std::cerr << "[config] Failed to load config: " << e.what() << "\n";
        return 1;
    }

    // ── Database ──────────────────────────────────────────────────────────────
    std::unique_ptr<Database> db;
    try {
        db = std::make_unique<Database>(cfg.database);
        db->run_migrations();
        std::cout << "[db] Migrations applied successfully\n";
    } catch (const std::exception& e) {
        std::cerr << "[db] Failed to initialize database: " << e.what() << "\n";
        return 1;
    }

    // ── Auth ──────────────────────────────────────────────────────────────────
    if (cfg.jwt.key_source == JwtKeySource::JWKS
            && (cfg.jwt.issuer.empty() || cfg.jwt.audience.empty())) {
        std::cerr << "WARNING: JWT issuer/audience not configured — tokens from any audience will be accepted\n";
    }

    auto jwks = std::make_shared<JwksManager>(cfg.jwt);

    JwtVerifier verifier(cfg.jwt, cfg.oauth.groups_claim, jwks);

    OAuthManager oauth(cfg.oauth);

    // ── Services ──────────────────────────────────────────────────────────────
    SessionManager sessions(*db);
    UserService    users(*db);
    AppService     apps(*db);
    GroupService   groups(*db);
    LicenseService licenses(*db, cfg.free_quota);

    // ── Background expiry thread ───────────────────────────────────────────────
    std::thread expiry_thread(expiry_loop, std::ref(licenses), std::ref(sessions));

    // ── Handlers ──────────────────────────────────────────────────────────────
    OAuthHandler       oauth_handler(oauth, verifier, sessions, users, cfg.oauth);
    AppHandler         app_handler(apps);
    LicenseHandler     lic_handler(licenses, apps);
    GroupHandler       grp_handler(groups, licenses, cfg.oauth);
    LicenseCheckHandler chk_handler(apps, groups, licenses);

    // ── Crow app + middleware ─────────────────────────────────────────────────
    AuthMiddleware auth_mw(sessions, verifier, users, cfg.oauth);
    CrowApp crow_app(auth_mw);

    // Uncaught exceptions become JSON 500s — never leak internals to clients
    crow_app.exception_handler([](crow::response& res) {
        res.code = 500;
        res.set_header("Content-Type", "application/json");
        res.body = nlohmann::json{{"error", "Internal server error"}}.dump();
    });

    // Crow logging: disable noisy request logs in production, keep errors
    if (!cfg.server.debug) {
        crow::logger::setLogLevel(crow::LogLevel::Warning);
    }

    // ── API Routes ────────────────────────────────────────────────────────────
    register_routes(crow_app, oauth_handler, app_handler, lic_handler,
                    grp_handler, chk_handler, cfg);

    const std::string& static_dir = cfg.server.static_dir;
    if (fs::exists(static_dir) && fs::is_directory(static_dir)) {
        auto serve_file = [&static_dir](const std::string& rel_path, crow::response& res) {
            auto file_path = fs::path(static_dir) / rel_path;
            std::error_code ec;
            auto canonical = fs::canonical(file_path, ec);
            auto base      = fs::canonical(fs::path(static_dir), ec);
            if (!ec && fs::is_regular_file(canonical)
                    && canonical.string().find(base.string()) == 0) {
                std::ifstream f(canonical, std::ios::binary);
                std::ostringstream ss; ss << f.rdbuf();
                res.body = ss.str();
                std::string ext = canonical.extension().string();
                if (ext == ".html")       res.set_header("Content-Type", "text/html; charset=utf-8");
                else if (ext == ".js")    res.set_header("Content-Type", "application/javascript");
                else if (ext == ".css")   res.set_header("Content-Type", "text/css");
                else if (ext == ".svg")   res.set_header("Content-Type", "image/svg+xml");
                else if (ext == ".ico")   res.set_header("Content-Type", "image/x-icon");
                else if (ext == ".woff2") res.set_header("Content-Type", "font/woff2");
                else if (ext == ".json")   res.set_header("Content-Type", "application/json");
                else if (ext == ".wasm")   res.set_header("Content-Type", "application/wasm");
                else if (ext == ".map")    res.set_header("Content-Type", "application/json");
                else if (ext == ".png")    res.set_header("Content-Type", "image/png");
                else if (ext == ".jpg")    res.set_header("Content-Type", "image/jpeg");
                else if (ext == ".jpeg")   res.set_header("Content-Type", "image/jpeg");
                else if (ext == ".webp")   res.set_header("Content-Type", "image/webp");
                else if (ext == ".webm")   res.set_header("Content-Type", "video/webm");
                else if (ext == ".webmanifest") res.set_header("Content-Type", "application/manifest+json");
                else                      res.set_header("Content-Type", "application/octet-stream");
                res.code = 200;
            } else {
                res.code = 404;
            }
            res.end();
        };

        CROW_ROUTE(crow_app, "/assets/<path>")
        ([serve_file](const crow::request&, crow::response& res, std::string path) {
            serve_file("assets/" + path, res);
        });

        CROW_ROUTE(crow_app, "/")
        ([&static_dir, serve_file](const crow::request&, crow::response& res) {
            serve_file("index.html", res);
        });

        CROW_ROUTE(crow_app, "/<path>")
        ([&static_dir, serve_file](const crow::request&, crow::response& res, std::string path) {
            auto file_path = fs::path(static_dir) / path;
            if (fs::is_regular_file(file_path)) {
                serve_file(path, res);
            } else {
                serve_file("index.html", res);
            }
        });

        std::cout << "[static] Serving frontend from " << static_dir << "\n";
    } else {
        std::cout << "[static] No static dir at " << static_dir << "\n";
        CROW_ROUTE(crow_app, "/")
        ([]() { return crow::response(200, "License Server running"); });
    }

    // ── Signal handling (graceful shutdown) ───────────────────────────────────
    std::signal(SIGINT,  [](int) { g_running.store(false, std::memory_order_relaxed); });
    std::signal(SIGTERM, [](int) { g_running.store(false, std::memory_order_relaxed); });

    // ── Start server ──────────────────────────────────────────────────────────
    std::cout << "[server] Starting license_server on "
              << cfg.server.host << ":" << cfg.server.port
              << (cfg.server.debug ? " [DEBUG]" : "")
              << "\n";

    crow_app
        .bindaddr(cfg.server.host)
        .port(cfg.server.port)
        .multithreaded()
        .run();

    // ── Shutdown ──────────────────────────────────────────────────────────────
    g_running.store(false, std::memory_order_relaxed);
    if (expiry_thread.joinable()) {
        expiry_thread.join();
    }

    std::cout << "[server] Shutdown complete\n";
    return 0;
}
